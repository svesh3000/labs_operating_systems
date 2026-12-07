#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>
#include <unistd.h>
#include "mesg.h"

static volatile sig_atomic_t stop_requested = 0;

void handle_sigint(int signo)
{
  (void)signo;
  stop_requested = 1;
}

int main(void)
{
  key_t key;
  int msgid;

  struct sigaction sa = {0};
  struct sigaction old_sa;

  Message request;
  Message response;

  printf("Server started. PID = %ld\n", (long)getpid());

  if ((key = ftok("server", 'A')) == (key_t)-1)
  {
    perror("ftok");
    return 1;
  }

  if ((msgid = msgget(key, PERM | IPC_CREAT)) < 0)
  {
    perror("msgget");
    return 1;
  }

  sa.sa_handler = handle_sigint;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGINT, &sa, &old_sa) < 0)
  {
    perror("sigaction");
    msgctl(msgid, IPC_RMID, NULL);
    return 1;
  }

  printf("Server: message queue created, id = %d\n", msgid);

  while (!stop_requested)
  {
    request.mtype = REQUEST_TYPE;

    ssize_t n = msgrcv(msgid, &request, MESSAGE_SIZE, REQUEST_TYPE, 0);

    if (n < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }

      perror("msgrcv");

      kill(getpid(), SIGINT);
      continue;
    }

    if ((size_t)n != MESSAGE_SIZE)
    {
      fprintf(stderr, "Server: invalid message size\n");
      continue;
    }

    printf("Server: received message: %s\n", request.buff);

    response = request;
    response.mtype = RESPONSE_TYPE;

    snprintf(response.buff, sizeof(response.buff), "Server received: %.60s", request.buff);

    if (msgsnd(request.reply_queue_id, &response, MESSAGE_SIZE, 0) < 0)
    {
      perror("msgsnd");
      continue;
    }

    printf("Server: response sent\n");
    fflush(stdout);
  }

  if (msgctl(msgid, IPC_RMID, NULL) < 0)
  {
    perror("msgctl");
  }

  if (sigaction(SIGINT, &old_sa, NULL) < 0)
  {
    perror("sigaction");
  }

  printf("Server: stopped\n");

  return 0;
}
