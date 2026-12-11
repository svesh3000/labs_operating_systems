#ifndef SHMEM_H
#define SHMEM_H

#define MAXBUFF 80
#define PERM 0666

#define CLIENT_TO_SERVER 0
#define SERVER_TO_CLIENT 1

#define MSG_FILENAME -1
#define MSG_ERROR -2
#define MSG_EOF 0

typedef struct mem_msg
{
  int segment;
  char buff[MAXBUFF];
} Message;

#endif

