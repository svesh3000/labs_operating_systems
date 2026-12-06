#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

#define SEND_SIGINT_FROM_HANDLER 0

void sig_handler(int sig)
{
  printf("Signal %d is coming\n", sig);
  fflush(stdout);
  sleep(60);

#if SEND_SIGINT_FROM_HANDLER
  if (kill(getpid(), SIGINT) == -1)
  {
    perror("kill");
  }
#endif
}

void (*mysig(int sig, void (*handler)(int)))(int)
{
  struct sigaction act, oldact;

  act.sa_handler = handler;
  sigemptyset(&act.sa_mask);
  sigaddset(&act.sa_mask, SIGINT);
  act.sa_flags = 0;

  if (sigaction(sig, &act, &oldact) < 0)
  {
    return SIG_ERR;
  }

  return oldact.sa_handler;
}

int main(void)
{
  struct sigaction act;

  printf("Sigact pid=%d\n", getpid());
  fflush(stdout);

  act.sa_handler = SIG_DFL;
  sigemptyset(&act.sa_mask);
  act.sa_flags = 0;

  if (sigaction(SIGINT, &act, NULL) < 0)
  {
    perror("sigaction SIGINT");
    return 1;
  }

  if (mysig(SIGUSR1, sig_handler) == SIG_ERR)
  {
    perror("sigaction SIGUSR1");
    return 1;
  }

  if (mysig(SIGUSR2, sig_handler) == SIG_ERR)
  {
    perror("sigaction SIGUSR2");
    return 1;
  }

  printf("Waiting for signals...\n");
  fflush(stdout);

  while (1)
  {
    pause();
  }

  return 0;
}
