#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <time.h>

#define USER_FILE "users.txt"
#define CHAMP_FILE "championships.txt"
#define MATCH_FILE "matches.txt"
#define PART_FILE "participanti.txt"
#define PROB_FILE "problems.txt"
#define PORT 2728

pthread_mutex_t file_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t camp_lock = PTHREAD_MUTEX_INITIALIZER;

extern int errno;

typedef struct thData
{
    int idThread;
    int cl;
} thData;

static void *treat(void *);
void raspunde(void *);

typedef enum
{
    ROLE_GUEST = 0,
    ROLE_USER = 1,
    ROLE_ADMIN = 2
} UserRole;

typedef enum
{
    CAT_NONE = 0,
    CAT_ACADEMIC = 1,
    CAT_GAMES = 2
} Category;

typedef struct
{
    int islogged;
    int userid;
    UserRole role;
    Category selected_category;
    char username[100];
} Session;

typedef struct
{
    int id;
    char nume[50];
    char joc[50];
    char data[20];
    char ora[10];
    int durata;
    int nr_probleme;
    int tip_campionat;
    int categorie;
    int max_jucatori;
    int jucatori_curenti;
} Campionat;

Campionat v_camp[1000];
int nr = 0;

void incarca_tot()
{
    FILE *f = fopen(CHAMP_FILE, "r");
    if (!f)
        return;

    nr = 0;
    while (fscanf(f, "%d %s %s %s %s %d %d %d %d %d %d",
                  &v_camp[nr].id,
                  v_camp[nr].nume,
                  v_camp[nr].joc,
                  v_camp[nr].data,
                  v_camp[nr].ora,
                  &v_camp[nr].durata,
                  &v_camp[nr].nr_probleme,
                  &v_camp[nr].tip_campionat,
                  &v_camp[nr].categorie,
                  &v_camp[nr].max_jucatori,
                  &v_camp[nr].jucatori_curenti) == 11)
    {
        nr++;
    }
    fclose(f);
}

void salveaza()
{
    FILE *f = fopen(CHAMP_FILE, "w");
    if (!f)
        return;

    for (int i = 0; i < nr; i++)
    {
        fprintf(f, "%d %s %s %s %s %d %d %d %d %d %d\n",
                v_camp[i].id,
                v_camp[i].nume,
                v_camp[i].joc,
                v_camp[i].data,
                v_camp[i].ora,
                v_camp[i].durata,
                v_camp[i].nr_probleme,
                v_camp[i].tip_campionat,
                v_camp[i].categorie,
                v_camp[i].max_jucatori,
                v_camp[i].jucatori_curenti);
    }
    fclose(f);
}

int verifica_in_fisier(char *user, char *pass)
{
    pthread_mutex_lock(&file_lock); // lock sa nu citesc cat timp altcineva scrie
    FILE *f = fopen(USER_FILE, "r");

    if (f == NULL)
    {
        printf("Eroare: Nu pot deschide %s\n", USER_FILE);
        pthread_mutex_unlock(&file_lock);
        return -1;
    }

    char line[256], f_user[50], f_pass[50], f_mail[100];
    int f_role, gasit = -1;

    printf("Caut user: [%s] cu parola: [%s]\n", user, pass);

    while (fgets(line, sizeof(line), f))
    {

        int len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
        {
            line[len - 1] = '\0';
        }

        int elem = sscanf(line, "%s %s %s %d", f_user, f_pass, f_mail, &f_role); // verifica sa fie 4 elemente

        if (elem == 4)
        {
            printf("Compar cu fisier: User=[%s] Pass=[%s]\n", f_user, f_pass);

            if (strcmp(user, f_user) == 0 && strcmp(pass, f_pass) == 0) // verifica parola si usernameul
            {
                printf("POTRIVIRE REUSITA! Rol: %d\n", f_role);
                gasit = f_role;
                break;
            }
        }
    }
    fclose(f);
    pthread_mutex_unlock(&file_lock);
    return gasit;
}

int adauga_in_fisier(char *user, char *pass, char *mail)
{
    pthread_mutex_lock(&file_lock);
    FILE *fr = fopen(USER_FILE, "r");
    if (fr)
    {
        char line[256], f_user[50];
        while (fgets(line, sizeof(line), fr))
        {
            sscanf(line, "%s", f_user);
            if (strcmp(user, f_user) == 0)
            {
                fclose(fr);
                pthread_mutex_unlock(&file_lock);
                return 0; // Exista deja
            }
        }
        fclose(fr);
    }
    FILE *f_append = fopen(USER_FILE, "a");
    if (!f_append)
    {
        pthread_mutex_unlock(&file_lock);
        return -1;
    }
    fprintf(f_append, "%s %s %s %d\n", user, pass, mail, ROLE_USER); // adauga si da automat rol de user
    fclose(f_append);
    pthread_mutex_unlock(&file_lock);
    return 1;
}

void gaseste_email(char *username, char *dest_email)
{
    pthread_mutex_lock(&file_lock);
    FILE *f = fopen(USER_FILE, "r");
    strcpy(dest_email, "");

    if (f)
    {
        char line[256], u[50], p[50], m[100];
        int r;
        while (fgets(line, sizeof(line), f))
        {
            if (sscanf(line, "%s %s %s %d", u, p, m, &r) == 4)
            {
                if (strcmp(u, username) == 0)
                {
                    strcpy(dest_email, m); // caut cu ajutorul usernamului si iau emailul
                    break;
                }
            }
        }
        fclose(f);
    }
    pthread_mutex_unlock(&file_lock);
}

void trimite_email(char *destinatar, char *subiect, char *mesaj)
{
    sleep(1);

    printf("Destinatar: %s\n", destinatar);
    printf("Subiect:    %s\n", subiect);
    printf("Mesaj:      %s\n", mesaj);
    printf("[MAIL] Trimis cu succes (SIMULAT) catre %s\n\n", destinatar);
}

void citeste_text_lung(int cl, char *destinatie, int marime_max)
{
    char buffer[1024];
    char temp_total[4096] = "";
    int n;

    char info[] = "(Scrie textul. Cand termini, pune '.' pe un rand nou si da enter)\n> ";
    write(cl, info, strlen(info));

    while (1)
    {
        bzero(buffer, 1024);
        n = read(cl, buffer, 1023);
        if (n <= 0)
            break;
        buffer[n] = 0;

        if (strcmp(buffer, ".\n") == 0 || strcmp(buffer, ".\r\n") == 0) // verific daca linia e doar plus
        {
            break;
        }

        int len = strlen(buffer);
        if (len >= 2 && buffer[len - 2] == '.' && buffer[len - 1] == '\n') // daca s a pus punct il stergem si punem lia in total
        {
            buffer[len - 2] = 0;
            strcat(temp_total, buffer);
            break;
        }

        if (strlen(temp_total) + strlen(buffer) < marime_max) // daca dupa ce adaugam o linie noua nu depasim lungimea maxima adaugam la text total
        {
            strcat(temp_total, buffer);
        }
        else
        {
            char *msg = "Limita de text atinsa.\n";
            write(cl, msg, strlen(msg));
            break;
        }
    }

    int final_len = strlen(temp_total);
    if (final_len > 0 && temp_total[final_len - 1] == '\n') // stergem endlinenul
        temp_total[final_len - 1] = 0;

    strcpy(destinatie, temp_total);
}

void login(int cl, Session *s)
{
    char user[100], pass[100];
    char raspuns[256], buffer[1024];
    int n;

    if (s->islogged)
    {
        sprintf(raspuns, "Esti deja logat ca %s!\n", s->username);
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    sprintf(raspuns, "User: ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    n = read(cl, buffer, 1024);
    if (n <= 0)
        return;

    buffer[n] = 0;
    buffer[strcspn(buffer, "\r\n")] = 0;
    strcpy(user, buffer);

    sprintf(raspuns, "Parola: ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    n = read(cl, buffer, 1024);
    if (n <= 0)
        return;

    buffer[n] = 0;

    buffer[strcspn(buffer, "\r\n")] = 0;
    strcpy(pass, buffer);

    int role = verifica_in_fisier(user, pass);

    if (role != -1)
    {
        s->islogged = 1;
        s->role = role;
        s->selected_category = CAT_NONE;
        strcpy(s->username, user);

        sprintf(raspuns, "Bine ai venit %s!\n", s->username);

        if (role == ROLE_ADMIN)
            strcat(raspuns, "--- ADMIN MENU ---\n1. Campionate_Noi\n2. Logout\n3. Adauga_Probleme\n4. Reprogrameaza\n5. Vezi_Campionate\n6. Start <id_game>\n7.Runda_Urmatoare\n");
        else
        {
            strcat(raspuns, "--- ALEGE CATEGORIA ---\nScrie 'Academic' pentru concursuri scolare.\nScrie 'Games' pentru jocuri.\n");
        }
    }
    else
    {
        sprintf(raspuns, "Date incorecte.\n");
    }

    write(cl, raspuns, strlen(raspuns));
}

void fa_register(int cl, Session *s)
{
    char user[100], pass[100], mail[100];
    char raspuns[256], buffer[1024];

    if (s->islogged)
    {
        sprintf(raspuns, "Da logout inainte de a crea cont nou.\n");
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    sprintf(raspuns, "User nou: ");
    write(cl, raspuns, strlen(raspuns));
    read(cl, buffer, 1024);
    int lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
    {
        buffer[lun - 1] = '\0';
    }
    strcpy(user, buffer);

    sprintf(raspuns, "Parola: ");
    write(cl, raspuns, strlen(raspuns));
    read(cl, buffer, 1024);
    if (lun > 0 && buffer[lun - 1] == '\n')
    {
        buffer[lun - 1] = '\0';
    }
    strcpy(pass, buffer);

    sprintf(raspuns, "Email: ");
    write(cl, raspuns, strlen(raspuns));
    read(cl, buffer, 1024);
    if (lun > 0 && buffer[lun - 1] == '\n')
    {
        buffer[lun - 1] = '\0';
    }
    strcpy(mail, buffer);

    int res = adauga_in_fisier(user, pass, mail);
    if (res == 1)
        sprintf(raspuns, "Cont creat! Scrie LOGIN.\n");
    else if (res == 0)
        sprintf(raspuns, "Userul deja exista.\n");
    else
        sprintf(raspuns, "Eroare server.\n");

    write(cl, raspuns, strlen(raspuns));
}

void arata_campionate(int cl, Session *s)
{
    pthread_mutex_lock(&camp_lock);
    char raspuns[4096] = ""; // buffer temporar
    char buffer[512];        // Buffer mai mare

    if (nr == 0)
    {
        strcpy(raspuns, "Nu exista niciun campionat momentan.\n");
    }
    else
    {
        char *nume_categorie;

        if (s->selected_category == CAT_ACADEMIC)
        {
            nume_categorie = "ACADEMIC";
        }
        else if (s->selected_category == CAT_GAMES)
        {
            nume_categorie = "GAMES";
        }
        else
        {
            nume_categorie = "TOATE";
        }

        sprintf(raspuns, "---(%s) ---\n", nume_categorie);
        strcat(raspuns, "ID     | Nume           | Joc            | Data   Ora   | Tip       | Locuri\n");
        strcat(raspuns, "--------------------------------------------------------------------------\n");
        int gasit_ceva = 0;

        for (int i = 0; i < nr; i++)
        {
            printf("[DEBUG VIEW] ID:%d Nume:%s Cat:%d (UserSelect:%d)\n",
                   v_camp[i].id, v_camp[i].nume, v_camp[i].categorie, s->selected_category);

            if (s->role == ROLE_USER && s->selected_category != CAT_NONE)
            {
                if (v_camp[i].categorie != s->selected_category)
                    continue;
            }

            gasit_ceva = 1;

            char tip_text[20];
            if (v_camp[i].tip_campionat == 1)
                strcpy(tip_text, "Clasament");
            else
                strcpy(tip_text, "1 vs 1");

            sprintf(buffer, "%-6d | %-14.14s | %-14.14s | %s %s | %-9s | %d/%d\n",
                    v_camp[i].id,
                    v_camp[i].nume,
                    v_camp[i].joc,
                    v_camp[i].data, v_camp[i].ora,
                    tip_text,
                    v_camp[i].jucatori_curenti, v_camp[i].max_jucatori);
            strcat(raspuns, buffer);
        }

        if (!gasit_ceva)
        {
            strcat(raspuns, "Nu exista campionate in aceasta categorie.\n");
        }
    }
    pthread_mutex_unlock(&camp_lock);
    write(cl, raspuns, strlen(raspuns));
}

void inscriere(int cl, char *arg_id, Session *s)
{
    char raspuns[256];
    char user_email[100];
    char email_body[1024];

    if (!arg_id)
    {
        sprintf(raspuns, "Format: Join <id>\n");
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    int id = atoi(arg_id);
    int ok = 0;

    gaseste_email(s->username, user_email);

    pthread_mutex_lock(&camp_lock);
    for (int i = 0; i < nr; i++)
    {
        if (v_camp[i].id == id)
        {
            ok = 1;
            if (v_camp[i].jucatori_curenti < v_camp[i].max_jucatori)
            {
                v_camp[i].jucatori_curenti++;
                salveaza();

                if (strlen(user_email) > 0)
                    sprintf(raspuns, "Cerere primita. Verifica emailul: %s\n", user_email);
                else
                    sprintf(raspuns, "Cerere primita. (Nu ai email in baza de date)\n");

                if (strlen(user_email) > 0)
                {
                    if (v_camp[i].tip_campionat == 2)
                    {

                        if (v_camp[i].jucatori_curenti % 2 != 0)
                        {
                            sprintf(email_body, "Salut %s,\n\nTe-ai inscris la %s (%s).\nSNu am gasit inca un partener . Te vom anunta cand se inscrie cineva.\n\nData: %s Ora: %s", s->username, v_camp[i].nume, v_camp[i].joc, v_camp[i].data, v_camp[i].ora);
                            trimite_email(user_email, "STATUS: In asteptare partener", email_body);
                        }
                        else
                        {
                            sprintf(email_body, "Salut %s,\nti-am gasit partener pentru %s (%s).\n\nData: %s Ora: %s", s->username, v_camp[i].nume, v_camp[i].joc, v_camp[i].data, v_camp[i].ora);
                            trimite_email(user_email, "CONFIRMARE: Partener gasit!", email_body);
                        }
                    }
                    else
                    {
                        sprintf(email_body, "Salut %s,\n\nInscrierea ta la campionatul %s (%s) a fost confirmata.\n\nData: %s Ora: %s", s->username, v_camp[i].nume, v_camp[i].joc, v_camp[i].data, v_camp[i].ora);
                        trimite_email(user_email, "CONFIRMARE INSCRIERE", email_body);
                    }
                }
            }
            else
            {
                sprintf(raspuns, "Eroare: Campionatul e plin!\n");
            }
            break;
        }
    }
    pthread_mutex_unlock(&camp_lock);
    FILE *fp = fopen("participanti.txt", "a");
    fprintf(fp, "%d %s\n", id, s->username);
    fclose(fp);

    if (!ok)
        sprintf(raspuns, "Eroare: ID-ul %d nu exista.\n", id);
    write(cl, raspuns, strlen(raspuns));
}

void creare_campionat(int cl)
{
    char buffer[1024], raspuns[1024];
    Campionat c;
    int lun;

    sprintf(raspuns, "Nume (fara spatii): ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    strcpy(c.nume, buffer);

    sprintf(raspuns, "Joc/Materie(fara spatii): ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    strcpy(c.joc, buffer);

    sprintf(raspuns, "Data (ZZ.LL.AAAA): ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    strcpy(c.data, buffer);

    sprintf(raspuns, "Ora (HH:MM): ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    strcpy(c.ora, buffer);

    sprintf(raspuns, "Categorie (1=Academic, 2=Games): ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    c.categorie = atoi(buffer);

    sprintf(raspuns, "Tip (1=Clasament, 2=1v1): ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    c.tip_campionat = atoi(buffer);

    sprintf(raspuns, "Max jucatori/participanti: ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    read(cl, buffer, 1024);
    lun = strlen(buffer);
    if (lun > 0 && buffer[lun - 1] == '\n')
        buffer[lun - 1] = '\0';
    c.max_jucatori = atoi(buffer);

    c.durata = 2;
    c.nr_probleme = 5;
    c.jucatori_curenti = 0;

    pthread_mutex_lock(&camp_lock);
    int id_nou, exista;
    do
    {
        exista = 0;
        id_nou = rand() % 900000 + 100000;
        for (int i = 0; i < nr; i++)
            if (v_camp[i].id == id_nou)
                exista = 1;
    } while (exista);

    c.id = id_nou;
    v_camp[nr++] = c;
    salveaza();
    pthread_mutex_unlock(&camp_lock);

    sprintf(raspuns, "Campionat creat! ID: %d\n", id_nou);
    write(cl, raspuns, strlen(raspuns));
}

void adauga_probleme(int cl)
{
    char buffer[1024], raspuns[1024];
    char id_camp[20], intrebare[4096], corect[4096], pct[20];
    int count = 0;

    sprintf(raspuns, "ID Campionat: ");
    write(cl, raspuns, strlen(raspuns));

    bzero(buffer, 1024);
    if (read(cl, buffer, 1024) <= 0)
        return;
    buffer[strcspn(buffer, "\r\n")] = 0;
    strcpy(id_camp, buffer);
    int id_int = atoi(id_camp);

    int este_valid = 0;

    pthread_mutex_lock(&camp_lock);
    for (int i = 0; i < nr; i++)
    {
        if (v_camp[i].id == id_int)
        {
            if (v_camp[i].categorie == CAT_ACADEMIC)
            {
                este_valid = 1;
            }
            else
            {
                este_valid = 2;
            }
            break;
        }
    }
    pthread_mutex_unlock(&camp_lock);

    if (este_valid == 0)
    {
        sprintf(raspuns, "Eroare: ID-ul %d nu a fost gasit.\n", id_int);
        write(cl, raspuns, strlen(raspuns));
        return;
    }
    else if (este_valid == 2)
    {
        sprintf(raspuns, "Eroare: Nu poti adauga probleme la un campionat de GAMING!\n");
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    while (1)
    {

        sprintf(raspuns, "\n--- Adaugare Intrebare #%d ---\n", count + 1);
        write(cl, raspuns, strlen(raspuns));

        citeste_text_lung(cl, intrebare, sizeof(intrebare));

        sprintf(raspuns, "Raspuns Corect:\n");
        write(cl, raspuns, strlen(raspuns));

        citeste_text_lung(cl, corect, sizeof(corect));

        sprintf(raspuns, "Punctaj: ");
        write(cl, raspuns, strlen(raspuns));

        bzero(buffer, 1024);
        read(cl, buffer, 1024);
        buffer[strcspn(buffer, "\r\n")] = 0;
        strcpy(pct, buffer);

        pthread_mutex_lock(&file_lock);
        FILE *f = fopen(PROB_FILE, "a");
        if (f)
        {
            fprintf(f, "CAMP_ID: %s\n", id_camp);
            fprintf(f, "Q: %s\n", intrebare);
            fprintf(f, "A: %s\n", corect);
            fprintf(f, "PCT: %s\n", pct);

            fclose(f);
            count++;
        }
        pthread_mutex_unlock(&file_lock);

        sprintf(raspuns, "Problema salvata! Adaugi alta? (y/n): ");
        write(cl, raspuns, strlen(raspuns));

        bzero(buffer, 1024);
        read(cl, buffer, 1024);
        if (buffer[0] != 'y' && buffer[0] != 'Y')
            break;
    }

    sprintf(raspuns, "Gata, au fost adaugate %d probleme.\n", count);
    write(cl, raspuns, strlen(raspuns));
}

void schimba_program(int cl)
{
    char buffer[1024], raspuns[1024];
    char data_noua[20], ora_noua[10];
    int id_cautat, gasit = 0;

    sprintf(raspuns, "ID Campionat: ");
    write(cl, raspuns, strlen(raspuns));
    read(cl, buffer, 1024);
    buffer[strcspn(buffer, "\r\n")] = 0;
    id_cautat = atoi(buffer);

    sprintf(raspuns, "Data noua (ZZ.LL.AAAA): ");
    write(cl, raspuns, strlen(raspuns));
    read(cl, buffer, 1024);
    buffer[strcspn(buffer, "\r\n")] = 0;
    strcpy(data_noua, buffer);

    sprintf(raspuns, "Ora noua (HH:MM): ");
    write(cl, raspuns, strlen(raspuns));
    read(cl, buffer, 1024);
    buffer[strcspn(buffer, "\r\n")] = 0;
    strcpy(ora_noua, buffer);

    pthread_mutex_lock(&camp_lock);
    for (int i = 0; i < nr; i++)
    {
        if (v_camp[i].id == id_cautat)
        {
            strcpy(v_camp[i].data, data_noua);
            strcpy(v_camp[i].ora, ora_noua);
            salveaza();
            gasit = 1;
            break;
        }
    }
    pthread_mutex_unlock(&camp_lock);

    if (gasit)
        sprintf(raspuns, "Program modificat cu succes!\n");
    else
        sprintf(raspuns, "ID-ul nu a fost gasit.\n");

    write(cl, raspuns, strlen(raspuns));
}

void genereaza_scor(int tip, int *s1, int *s2)
{
    if (tip == 1)
    {
        *s1 = rand() % 101;
        *s2 = rand() % 101;
    }
    else
    {
        *s1 = rand() % 6;
        *s2 = rand() % 6;
        while (*s1 == *s2)
            *s2 = rand() % 6;
    }
}

void joaca(int cl, char *arg_id, char *username)
{
    char raspuns[4096];

    if (!arg_id)
    {
        sprintf(raspuns, "Eroare: folosire corecta: Play <id_meci>\n");
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    int id_cautat = atoi(arg_id);

    pthread_mutex_lock(&file_lock);

    FILE *f = fopen("matches.txt", "r");
    FILE *temp = fopen("temp_matches.txt", "w");

    if (!f || !temp)
    {
        pthread_mutex_unlock(&file_lock);
        write(cl, "Eroare server: fisiere meciuri.\n", 32);
        return;
    }

    int gasit = 0, jucat_deja = 0, nu_esti_tu = 0;
    int id, id_camp, runda, bracket, s1, s2, status;
    char p1[50], p2[50];

    int tip_campionat_curent = 1;
    char nume_joc[50] = "Concurs";

    while (fscanf(f, "%d %d %d %d %s %s %d %d %d",
                  &id, &id_camp, &runda, &bracket,
                  p1, p2, &s1, &s2, &status) != EOF)
    {
        if (id == id_cautat) // verifica daca esti tu si daca nu s-a jucat deja jocul
        {
            if (strcmp(p1, username) != 0 && strcmp(p2, username) != 0)
            {
                nu_esti_tu = 1;
            }
            else if (status == 1)
            {
                jucat_deja = 1;
            }
            else if (strcmp(p2, "WAITING") == 0)
            {
                gasit = 2;
            }
            else
            {
                gasit = 1;

                pthread_mutex_lock(&camp_lock);
                for (int i = 0; i < nr; i++)
                {
                    if (v_camp[i].id == id_camp)
                    {
                        tip_campionat_curent = v_camp[i].tip_campionat;
                        strcpy(nume_joc, v_camp[i].joc);
                        break;
                    }
                }
                pthread_mutex_unlock(&camp_lock);

                int nou_s1, nou_s2;
                genereaza_scor(tip_campionat_curent, &nou_s1, &nou_s2);

                int sunt_player1 = (strcmp(p1, username) == 0);
                char mesaj_final[100];

                if ((sunt_player1 && nou_s1 > nou_s2) || (!sunt_player1 && nou_s2 > nou_s1))
                    strcpy(mesaj_final, "AI CASTIGAT!");
                else
                    strcpy(mesaj_final, "AI PIERDUT.");

                if (tip_campionat_curent == 1)
                {
                    int punctajul_meu;
                    int punctajul_adv;

                    if (sunt_player1)
                    {
                        punctajul_meu = nou_s1;
                        punctajul_adv = nou_s2;
                    }
                    else
                    {
                        punctajul_meu = nou_s2;
                        punctajul_adv = nou_s1;
                    }
                    sprintf(raspuns,
                            "\n=== CLASAMENT (%s) ===\n"
                            "Punctajul tau: %d\n"
                            "Adversarul: %d\n",
                            nume_joc, punctajul_meu, punctajul_adv);
                }
                else
                {
                    char adversar[50];
                    if (sunt_player1)
                    {
                        strcpy(adversar, p2);
                    }
                    else
                    {
                        strcpy(adversar, p1);
                    }

                    sprintf(raspuns,
                            "\n--- Meci 1 vs 1 (%s) ---\n"
                            "Adversar: %s\n"
                            "Scor final: %s %d - %d %s\n"
                            "Rezultat: %s\n",
                            nume_joc,
                            adversar,
                            p1, nou_s1, nou_s2, p2,
                            mesaj_final);
                }

                fprintf(temp, "%d %d %d %d %s %s %d %d 1\n",
                        id, id_camp, runda, bracket,
                        p1, p2, nou_s1, nou_s2);
                continue;
            }
        }

        fprintf(temp, "%d %d %d %d %s %s %d %d %d\n",
                id, id_camp, runda, bracket,
                p1, p2, s1, s2, status);
    }

    fclose(f);
    fclose(temp);

    if (gasit == 1)
    {
        remove("matches.txt");
        rename("temp_matches.txt", "matches.txt");
    }
    else
    {
        remove("temp_matches.txt");
    }

    pthread_mutex_unlock(&file_lock);

    if (gasit == 2)
        strcpy(raspuns, "Inca nu ai adversar (WAITING).\n");
    else if (!gasit && nu_esti_tu)
        strcpy(raspuns, "Nu participi la acest meci.\n");
    else if (!gasit && jucat_deja)
        strcpy(raspuns, "Meciul a fost deja jucat.\n");
    else if (!gasit)
        strcpy(raspuns, "ID-ul meciului nu exista.\n");

    write(cl, raspuns, strlen(raspuns));
}

void runda_urmatoare(int cl, char *arg_id)
{
    char raspuns[2048];
    if (!arg_id)
    {
        sprintf(raspuns, "Folosire: Next_Round <id_campionat>\n");
        write(cl, raspuns, strlen(raspuns));
        return;
    }
    int id_cautat = atoi(arg_id);
}

void Start_campionat(int cl, char *arg_id)
{
    char raspuns[4096];

    if (!arg_id)
    {
        write(cl, "Folosire: Start <id_campionat>\n", 31);
        return;
    }

    int id_tinta = atoi(arg_id);
    int index_camp = -1;

    pthread_mutex_lock(&camp_lock);
    for (int i = 0; i < nr; i++)
    {
        if (v_camp[i].id == id_tinta)
        {
            index_camp = i;
            break;
        }
    }
    pthread_mutex_unlock(&camp_lock);

    if (index_camp == -1)
    {
        sprintf(raspuns, "Eroare: Campionatul %d nu exista.\n", id_tinta);
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    pthread_mutex_lock(&file_lock);

    FILE *f_part = fopen(PART_FILE, "r");
    if (!f_part)
    {
        pthread_mutex_unlock(&file_lock);
        write(cl, "Nu exista fisierul de participanti.\n", 36);
        return;
    }

    char jucatori[100][50];
    int nr_jucatori = 0;
    int id_tmp;
    char nume_tmp[50];

    while (fscanf(f_part, "%d %s", &id_tmp, nume_tmp) != EOF)
    {
        if (id_tmp == id_tinta)
        {
            strcpy(jucatori[nr_jucatori++], nume_tmp);
        }
    }
    fclose(f_part);

    if (nr_jucatori < 2)
    {
        pthread_mutex_unlock(&file_lock);
        sprintf(raspuns, "Prea putini jucatori (%d). Minim 2.\n", nr_jucatori);
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    FILE *f_matches = fopen(MATCH_FILE, "a");
    if (!f_matches)
    {
        pthread_mutex_unlock(&file_lock);
        write(cl, "Eroare la crearea meciurilor.\n", 30);
        return;
    }

    for (int i = 0; i < nr_jucatori; i++)
    {
        int r = rand() % nr_jucatori;
        char aux[50];
        strcpy(aux, jucatori[i]);
        strcpy(jucatori[i], jucatori[r]);
        strcpy(jucatori[r], aux);
    }

    int id_meci_start = rand() % 9000 + 1000; // prima pereche id
    int i = 0;

    while (i < nr_jucatori)
    {
        char p1[50], p2[50];
        strcpy(p1, jucatori[i]);

        if (i + 1 < nr_jucatori)
            strcpy(p2, jucatori[i + 1]);
        else
            strcpy(p2, "WAITING");

        fprintf(f_matches,
                "%d %d %d %d %s %s %d %d %d\n",
                id_meci_start + i,
                id_tinta,
                1,
                0,
                p1, p2,
                0, 0,
                0);

        i += 2;
    }

    fclose(f_matches);
    pthread_mutex_unlock(&file_lock);

    sprintf(raspuns,
            "Campionatul %d a fost pornit!\n"
            "Mod: 1 vs 1\n"
            "Participanti: %d\n",
            id_tinta, nr_jucatori);

    write(cl, raspuns, strlen(raspuns));
}

void curata_meciuri(int cl, char *arg_id)
{
    pthread_mutex_lock(&file_lock);
    if (arg_id == NULL || strcmp(arg_id, "all") == 0)
    {

        FILE *f = fopen("matches.txt", "w");
        if (f)
            fclose(f);
        write(cl, "Toate meciurile au fost sterse din sistem.\n", 43);
    }
    else
    {

        int id_tinta = atoi(arg_id);
        FILE *f = fopen("matches.txt", "r");
        FILE *temp = fopen("temp_matches.txt", "w");
        if (!f || !temp)
        {
            pthread_mutex_unlock(&file_lock);
            write(cl, "Eroare la accesarea fisierelor.\n", 33);
            return;
        }
        int id, ic, r, b, s1, s2, st;
        char p1[50], p2[50];
        while (fscanf(f, "%d %d %d %d %s %s %d %d %d", &id, &ic, &r, &b, p1, p2, &s1, &s2, &st) != EOF)
        {
            if (ic != id_tinta)
            {
                fprintf(temp, "%d %d %d %d %s %s %d %d %d\n", id, ic, r, b, p1, p2, s1, s2, st);
            }
        }
        fclose(f);
        fclose(temp);
        remove("matches.txt");
        rename("temp_matches.txt", "matches.txt");
        write(cl, "Meciurile campionatului specificat au fost curatate.\n", 53);
    }
    pthread_mutex_unlock(&file_lock);
}

void campionate_inscris(int cl, char *username)
{
    char raspuns[4096] = "";
    char linie_temp[256];
    int gasit = 0;

    pthread_mutex_lock(&file_lock);
    FILE *f = fopen("participanti.txt", "r");

    if (!f)
    {
        pthread_mutex_unlock(&file_lock);
        sprintf(raspuns, "Eroare: Fisierul de participanti nu exista.\n");
        write(cl, raspuns, strlen(raspuns));
        return;
    }

    strcat(raspuns, "\n=== LISTA TA DE INSCRIERI ===\n");
    char buffer_linie[256];
    int id_citit;
    char user_citit[100];

    printf("[DEBUG] Incep cautarea pentru userul: '%s'\n", username);

    while (fgets(buffer_linie, sizeof(buffer_linie), f))
    {
        buffer_linie[strcspn(buffer_linie, "\r\n")] = 0;

        if (sscanf(buffer_linie, "%d %s", &id_citit, user_citit) == 2)
        {
            printf("[DEBUG] Am citit din fisier -> ID: %d, User: '%s'\n", id_citit, user_citit);

            if (strcmp(user_citit, username) == 0)
            {
                gasit = 1;

                char nume_camp[50] = "Necunoscut";
                char joc_camp[50] = "-";

                pthread_mutex_lock(&camp_lock);
                for (int i = 0; i < nr; i++)
                {
                    if (v_camp[i].id == id_citit)
                    {
                        strcpy(nume_camp, v_camp[i].nume);
                        strcpy(joc_camp, v_camp[i].joc);
                        break;
                    }
                }
                pthread_mutex_unlock(&camp_lock);

                sprintf(linie_temp, "-> ID: %d | %s (%s)\n", id_citit, nume_camp, joc_camp);
                strcat(raspuns, linie_temp);
            }
        }
    }
    fclose(f);
    pthread_mutex_unlock(&file_lock);

    if (gasit == 0)
    {
        strcat(raspuns, "Nu am gasit nicio inscriere activa pentru tine.\n");
    }

    printf("[DEBUG] Cautare finalizata. Gasit: %d\n", gasit);
    write(cl, raspuns, strlen(raspuns));
}

int main()
{
    struct sockaddr_in server;
    struct sockaddr_in from;
    int sd;
    pthread_t th[100];
    int i = 0;

    srand(time(NULL));
    incarca_tot(); // Incarc datele la pornire

    if ((sd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    {
        perror("[server] Eroare la socket().\n");
        return errno;
    }

    int on = 1;
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    bzero(&server, sizeof(server));
    bzero(&from, sizeof(from));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(PORT);

    if (bind(sd, (struct sockaddr *)&server, sizeof(struct sockaddr)) == -1)
    {
        perror("[server] Eroare la bind().\n");
        return errno;
    }

    if (listen(sd, 5) == -1)
    {
        perror("[server] Eroare la listen().\n");
        return errno;
    }

    while (1)
    {
        int client;
        thData *td;
        int length = sizeof(from);

        printf("[server] Asteptam comada...\n");
        fflush(stdout);

        if ((client = accept(sd, (struct sockaddr *)&from, &length)) < 0)
        {
            perror("[server] Eroare la accept().\n");
            continue;
        }

        printf("[server] S-a conectat clientul cu descriptorul %d, de la adresa %s.\n",
               client, inet_ntoa(from.sin_addr));

        td = (struct thData *)malloc(sizeof(struct thData));
        td->idThread = i++;
        td->cl = client;

        pthread_create(&th[i], NULL, &treat, td);
    }
};

static void *treat(void *arg)
{
    struct thData tdL;
    tdL = *((struct thData *)arg);

    printf("[thread]- %d - Asteptam mesajul...\n", tdL.idThread);
    fflush(stdout);

    pthread_detach(pthread_self());

    raspunde((struct thData *)arg);

    close(tdL.cl);
    free(arg);

    return (NULL);
};

void raspunde(void *arg)
{
    struct thData tdL;
    tdL = *((struct thData *)arg);
    char buffer[1024], raspuns[256];
    int bytes;

    Session s;
    s.islogged = 0;
    s.role = ROLE_GUEST;
    bzero(s.username, 100);

    while (1)
    {
        bzero(buffer, 1024);
        bytes = read(tdL.cl, buffer, 1024);
        if (bytes <= 0)
            break;

        buffer[strcspn(buffer, "\r\n")] = 0;
        char *command = strtok(buffer, " ");

        if (command == NULL)
            continue;

        if (strcmp(command, "Login") == 0)
        {
            login(tdL.cl, &s);
        }
        else if (strcmp(command, "Register") == 0)
        {
            fa_register(tdL.cl, &s);
        }
        else if (s.islogged)
        {
            if (strcmp(command, "Logout") == 0)
            {
                s.islogged = 0;
                s.role = ROLE_GUEST;
                sprintf(raspuns, "Deconectat.\n");
                write(tdL.cl, raspuns, strlen(raspuns));
            }
            else if (s.role == ROLE_ADMIN)
            {
                if (strcmp(command, "Campionate_Noi") == 0)
                    creare_campionat(tdL.cl);
                else if (strcmp(command, "Adauga_Probleme") == 0)
                    adauga_probleme(tdL.cl);
                else if (strcmp(command, "Reprogrameaza") == 0)
                    schimba_program(tdL.cl);
                else if (strcmp(command, "Vezi_Campionate") == 0)
                    arata_campionate(tdL.cl, &s);
                else if (strcmp(command, "Start") == 0)

                {
                    char *id_param = strtok(NULL, " ");
                    Start_campionat(tdL.cl, id_param);
                }
                else if (strcmp(command, "Runda_Urmatoare") == 0)
                {
                    runda_urmatoare(tdL.cl, strtok(NULL, " "));
                }
                else
                write(tdL.cl, "Comanda necunoscuta Admin.\n", 28);
            }
            else if (s.role == ROLE_USER)
            {

                if (strcasecmp(command, "Academic") == 0)
                {
                    s.selected_category = CAT_ACADEMIC;
                    sprintf(raspuns, "ACADEMIC.\nComenzi:.\n1 Vezi_Campionate\n2. Join <id>\n3. Logout\n4.Play <id>\n5.Campionate_Inscris\n");
                    write(tdL.cl, raspuns, strlen(raspuns));
                }
                else if (strcasecmp(command, "Games") == 0)
                {
                    s.selected_category = CAT_GAMES;
                    sprintf(raspuns, "GAMES.\nComenzi:\n1. Vezi_Campionate\n2. Join <id>\n3. Logout\n4.Play <id>\n5.Campionate_Inscris\n");
                    write(tdL.cl, raspuns, strlen(raspuns));
                }
                else if (strcmp(command, "Vezi_Campionate") == 0)
                {
                    if (s.selected_category == CAT_NONE)
                        write(tdL.cl, "Alege intai categoria (Academic/Games)!\n", 40);
                    else
                        arata_campionate(tdL.cl, &s);
                }
                else if (strcmp(command, "Join") == 0)
                {
                    if (s.selected_category == CAT_NONE)
                        write(tdL.cl, "Alege intai categoria (Academic/Games)!\n", 40);
                    else
                        inscriere(tdL.cl, strtok(NULL, " "), &s);
                }
                else if (strcmp(command, "Play") == 0)
                {
                    if (s.selected_category == CAT_NONE)
                        write(tdL.cl, "Alege intai categoria (Academic/Games)!\n", 40);
                    else
                        joaca(tdL.cl, strtok(NULL, " "), s.username);
                }
                else if (strcmp(command, "Campionate_Inscris") == 0)
                {
                    if (s.selected_category == CAT_NONE)
                        write(tdL.cl, "Alege intai categoria (Academic/Games)!\n", 40);
                    else
                        campionate_inscris(tdL.cl, s.username);
                }
                else
                    write(tdL.cl, "Comanda necunoscuta.\n", 22);
            }
        }
        else
        {
            write(tdL.cl, "Trebuie sa te loghezi.\n", 24);
        }
    }
}
