#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>

extern int errno;

int port;

int main(int argc, char *argv[])
{
  int sd;
  struct sockaddr_in server;
  char buf[1024];
  char raspuns[2048]; 

  if (argc != 3)
  {
    printf("Sintaxa: %s <adresa_server> <port>\n", argv[0]);
    return -1;
  }

  port = atoi(argv[2]);

  if ((sd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
  {
    perror("Eroare la socket().\n");
    return errno;
  }

  server.sin_family = AF_INET;
  server.sin_addr.s_addr = inet_addr(argv[1]);
  server.sin_port = htons(port);

  if (connect(sd, (struct sockaddr *)&server, sizeof(struct sockaddr)) == -1)
  {
    perror("[client]Eroare la connect().\n");
    return errno;
  }

  printf("\n[client] Conectat la server.\n");
  printf("Bun Venit la Championships ARL.\n");
   printf("Ai deja cont ? Logheaza-te ca sa poti incepe.\n");
    printf("NU ai cont? Signup/Register.\n");

  while (1)
  {
   
    printf("\n[client] comanda/mesaj: ");
    fflush(stdout);

    bzero(buf, 1024);

    int n = read(0, buf, sizeof(buf));

    if (n <= 0)
      break; 

    buf[strcspn(buf, "\r\n")] = 0;

    if (write(sd, buf, strlen(buf)) <= 0)
    {
      perror("[client]Eroare la write() spre server.\n");
      break;
    }

    bzero(raspuns, 2048);
    int bytes_read = read(sd, raspuns, sizeof(raspuns) - 1); 

    if (bytes_read < 0)
    {
      perror("[client]Eroare la read() de la server.\n");
      break;
    }
    else if (bytes_read == 0)
    {
      printf("[client] Serverul a inchis conexiunea.\n");
      break;
    }

    raspuns[bytes_read] = 0;


    if (strstr(raspuns, "BYE") != NULL)
    {
      printf("%s\n", raspuns);
      printf("[client] Deconectare finalizata.\n");
      break;
    }

      printf("%s\n", raspuns);
    
  }

  close(sd);
  return 0;
}