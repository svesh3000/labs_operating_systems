#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>
#include "mesg.h"

int main(void)
{
  key_t key;
  int msgid;
  int reply_id;

  Message request = {0};
  Message response = {0};

  if ((key = ftok("server", 'A')) == (key_t)-1)
  {
    perror("ftok");
    return 1;
  }

  if ((msgid = msgget(key, 0)) < 0)
  {
    perror("msgget");
    return 1;
  }

  if ((reply_id = msgget(IPC_PRIVATE, PERM | IPC_CREAT)) < 0)
  {
    perror("msgget");
    return 1;
  }

  printf("Client: connected to server\n");
  printf("Client: input message:\n");

  if (fgets(request.buff, MAXBUFF, stdin) == NULL)
  {
    fprintf(stderr, "Client: input error\n");
    msgctl(reply_id, IPC_RMID, NULL);
    return 1;
  }

  request.buff[strcspn(request.buff, "\n")] = '\0';

  request.mtype = REQUEST_TYPE;
  request.reply_queue_id = reply_id;

  if (msgsnd(msgid, &request, MESSAGE_SIZE, 0) < 0)
  {
    perror("msgsnd");
    msgctl(reply_id, IPC_RMID, NULL);
    return 1;
  }

  printf("Client: message sent\n");

  if (msgrcv(reply_id, &response, MESSAGE_SIZE, RESPONSE_TYPE, 0) < 0)
  {
    perror("msgrcv");
    msgctl(reply_id, IPC_RMID, NULL);
    return 1;
  }

  printf("Client: server response: %s\n", response.buff);

  if (msgctl(reply_id, IPC_RMID, NULL) < 0)
  {
    perror("msgctl");
    return 1;
  }

  return 0;
}
