#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

pthread_t t2;

void sigusr1_handler(int sig)
{
  printf("Second thread received SIGUSR1 (%d)\n", sig);
  fflush(stdout);
  pthread_exit(NULL);
}

void * thread1(void * arg)
{
  sleep(1);
  /*
  printf("First thread sends SIGUSR1 to second thread\n");
  fflush(stdout);

  int result = pthread_kill(t2, SIGUSR1);

  if (result != 0)
  {
    printf("pthread_kill failed: %s\n", strerror(result));
  }
  else
  {
    printf("Signal sent successfully\n");
  }*/

  return NULL;
}

void * thread2(void * arg)
{
  printf("Second thread is waiting for SIGUSR1\n");
  fflush(stdout);

  while (1)
  {
    pause();
  }

  return NULL;
}

int main(void)
{
  pthread_t t1;
  int result;

  /*if (signal(SIGUSR1, sigusr1_handler) == SIG_ERR)
  {
  perror("signal");
  return 1;
  } */

  result = pthread_create(&t2, NULL, thread2, NULL);
  if (result != 0)
  {
    printf("pthread_create failed: %s\n", strerror(result));
    return 1;
  }

  result = pthread_create(&t1, NULL, thread1, NULL);
  if (result != 0)
  {
    printf("pthread_create failed: %s\n", strerror(result));
    return 1;
  }

  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  printf("Main: both threads finished\n");

  return 0;
}
