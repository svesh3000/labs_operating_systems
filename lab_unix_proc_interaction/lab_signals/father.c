#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

void son3_handler(int sig)
{
  signal(SIGUSR1, son3_handler);
  printf("son3: received SIGUSR1 (%d)\n", sig);
  fflush(stdout);
}

void son_process(int number)
{
  if (number == 1)
  {
    signal(SIGUSR1, SIG_DFL);
    printf("son1 is waiting, pid=%d (default)\n", getpid());
  }
  else if (number == 2)
  {
    signal(SIGUSR1, SIG_IGN);
    printf("son2 is waiting, pid=%d (ignored)\n", getpid());
  }
  else
  {
    signal(SIGUSR1, son3_handler);
    printf("son3 is waiting, pid=%d (handler)\n", getpid());
  }

  fflush(stdout);

  while (1)
  {
    pause();
  }
}

void save_process_table(const char * label)
{
  FILE * file = fopen("processes.txt", "a");

  if (file == NULL)
  {
    perror("fopen");
    return;
  }

  fprintf(file, "\n===== %s =====\n", label);
  fclose(file);

  char command[160];
  snprintf(command, sizeof(command), "ps -s %d -o pid,ppid,stat,cmd >> processes.txt", (int)getsid(0));

  system(command);
}

int main(void)
{
  pid_t sons[3];
  int i;

  FILE * file = fopen("processes.txt", "w");
  if (file == NULL)
  {
    perror("fopen");
    return 1;
  }
  fclose(file);

  printf("father is starting, pid=%d\n", getpid());
  fflush(stdout);
  for (i = 0; i < 3; i++)
  {
    sons[i] = fork();
    if (sons[i] < 0)
    {
      perror("fork");
      return 1;
    }

    if (sons[i] == 0)
    {
      son_process(i + 1);
      exit(0);
    }
  }

  sleep(1);

  save_process_table("BEFORE SIGUSR1");

  for (i = 0; i < 3; i++)
  {
    printf("father sends SIGUSR1 to son%d, pid=%d\n", i + 1, sons[i]);
    fflush(stdout);

    if (kill(sons[i], SIGUSR1) == -1)
    {
      perror("kill");
    }
  }

  waitpid(sons[0], NULL, 0);
  sleep(1);

  save_process_table("AFTER SIGUSR1");

  kill(sons[1], SIGTERM);
  kill(sons[2], SIGTERM);

  waitpid(sons[1], NULL, 0);
  waitpid(sons[2], NULL, 0);

  printf("father finished\n");

  return 0;
}
