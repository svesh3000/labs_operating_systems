#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

void sig_handler_usr1(int sig);
void sig_handler_usr2(int sig);

void restore_signals(void)
{
  signal(SIGUSR1, sig_handler_usr1);
  signal(SIGUSR2, sig_handler_usr2);
  signal(SIGINT, SIG_DFL);
  signal(SIGCHLD, SIG_IGN);
}

void sig_handler_usr1(int sig)
{
  restore_signals();
  printf("usr1 handler %d\n", sig);
  printf("pid=%d ppid=%d\n", getpid(), getppid());
  fflush(stdout);
}

void sig_handler_usr2(int sig)
{
  restore_signals();
  printf("usr2 handler %d\n", sig);
  printf("pid=%d ppid=%d\n", getpid(), getppid());
  fflush(stdout);
}

int main(void)
{
  pid_t son_pid;

  printf("sig_father is starting! pid=%d\n", getpid());
  fflush(stdout);

  signal(SIGUSR1, sig_handler_usr1);
  signal(SIGUSR2, sig_handler_usr2);
  signal(SIGINT, SIG_DFL);
  signal(SIGCHLD, SIG_IGN);

  son_pid = fork();
  if (son_pid < 0)
  {
    perror("fork");
    return 1;
  }
  else if (son_pid == 0)
  {
    execl("./sig_son", "sig_son", (char *)NULL);
    perror("execl");
    _exit(1);
  }

  printf("Father is waiting for signals...\n");
  fflush(stdout);
  while (1)
  {
    pause();
  }

  return 0;
}
