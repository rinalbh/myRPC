#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <syslog.h>
#include "common.h"

int
is_user_allowed (const char *username)
{
  FILE *fp = fopen (USERS_FILE, "r");
  if (!fp) return 0;

  char line[128];
  while (fgets (line, sizeof (line), fp))
    {
      char clean_user[128];
      if (sscanf (line, "%127s", clean_user) == 1)
        {
          if (strcmp (clean_user, username) == 0)
            {
              fclose (fp);
              return 1;
            }
        }
    }
  fclose (fp);
  return 0;
}

int
main (int argc, char **argv)
{
  /* Простейший уход в демон при ключе -d */
  if (argc > 1 && strcmp (argv[1], "-d") == 0)
    {
      if (fork () > 0) exit (EXIT_SUCCESS);
      setsid ();
      if (fork () > 0) exit (EXIT_SUCCESS);
      close (0); close (1); close (2);
    }

  openlog ("myRPC-server", LOG_PID, LOG_DAEMON);

  int server_fd = socket (AF_INET, SOCK_STREAM, 0);
  int opt = 1;
  setsockopt (server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof (opt));

  struct sockaddr_in addr;
  memset (&addr, 0, sizeof (addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons (1234); /* Порт жестко зашит для простоты */

  if (bind (server_fd, (struct sockaddr *) &addr, sizeof (addr)) < 0)
    {
      syslog (LOG_ERR, "Bind failed!");
      return 1;
    }

  listen (server_fd, 5);

  while (1)
    {
      int client_fd = accept (server_fd, NULL, NULL);
      if (client_fd < 0) continue;

      char buf[BUFFER_SIZE] = {0};
      int n = read (client_fd, buf, sizeof (buf) - 1);
      if (n <= 0) { close (client_fd); continue; }

      /* Разбор пакета вида "user:command" */
      char *colon = strchr (buf, ':');
      if (!colon) { close (client_fd); continue; }
      *colon = '\0';
      char *user = buf;
      char *cmd = colon + 1;

      if (!is_user_allowed (user))
        {
          write (client_fd, "1:Access denied", 15);
        }
      else
        {
          /* Выполняем команду напрямую через popen */
          FILE *pipe = popen (cmd, "r");
          char resp[BUFFER_SIZE] = {0};
          char final_resp[BUFFER_SIZE + 4] = {0};

          if (pipe)
            {
              int r = fread (resp, 1, sizeof (resp) - 1, pipe);
              resp[r] = '\0';
              pclose (pipe);
              snprintf (final_resp, sizeof (final_resp), "0:%s", resp);
            }
          else
            {
              snprintf (final_resp, sizeof (final_resp), "1:Execution failed");
            }
          write (client_fd, final_resp, strlen (final_resp));
        }
      close (client_fd);
    }
  return 0;
}