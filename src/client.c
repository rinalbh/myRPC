#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "common.h"

int
main (int argc, char **argv)
{
  if (argc < 4)
    {
      fprintf (stderr, "Usage: %s <ip> <port> <command>\n", argv[0]);
      return 1;
    }

  char *host = argv[1];
  int port = atoi (argv[2]);
  char *cmd = argv[3];

  char *user = getenv ("USER");
  if (!user) user = "user";

  int sock = socket (AF_INET, SOCK_STREAM, 0);
  struct sockaddr_in addr;
  memset (&addr, 0, sizeof (addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons (port);
  inet_pton (AF_INET, host, &addr.sin_addr);

  if (connect (sock, (struct sockaddr *) &addr, sizeof (addr)) < 0)
    {
      perror ("Connect failed");
      return 1;
    }

  char payload[BUFFER_SIZE];
  snprintf (payload, sizeof (payload), "%s:%s", user, cmd);
  write (sock, payload, strlen (payload));

  char resp[BUFFER_SIZE] = {0};
  int n = read (sock, resp, sizeof (resp) - 1);
  if (n > 0)
    {
      resp[n] = '\0';
      printf ("%s\n", resp);
    }

  close (sock);
  return 0;
}