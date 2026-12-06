#include <signal.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

int main(void)
{
  pid_t father_pid;
  father_pid = getppid();

  printf("sig_son is starting!\n");
  printf("pid=%d ppid=%d\n", getpid(), father_pid);
  fflush(stdout);

  if (kill(father_pid, SIGUSR1) == -1)
  {
    perror("kill");
    return 1;
  }
  else
  {
    printf("Send signal to father successfully!\n");
  }

  return 0;
}
