#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/types.h>
#include "shmem.h"

int sem_change(int semid, unsigned short num, short value)
{
  struct sembuf op = {num, value, 0};

  while (semop(semid, &op, 1) < 0)
  {
    if (errno == EINTR)
    {
      continue;
    }

    return -1;
  }

  return 0;
}

int main(void)
{
  key_t key = ftok("./server", 'A');
  if (key == (key_t)-1)
  {
    perror("Client: ftok");
    return 1;
  }

  int shmid = shmget(key, sizeof(Message), PERM);
  if (shmid < 0)
  {
    perror("Client: shmget");
    return 1;
  }

  Message * msg = (Message *)shmat(shmid, NULL, 0);
  if (msg == (void *)-1)
  {
    perror("Client: shmat");
    return 1;
  }

  int semid = semget(key, 2, PERM);
  if (semid < 0)
  {
    perror("Client: semget");
    shmdt(msg);
    return 1;
  }

  printf("Enter full file name: ");
  if (fgets(msg->buff, MAXBUFF, stdin) == NULL)
  {
    printf("Input error\n");
    shmdt(msg);
    return 1;
  }

  size_t len = strlen(msg->buff);
  if (len > 0 && msg->buff[len - 1] == '\n')
  {
    msg->buff[--len] = '\0';
  }

  if (len == 0)
  {
    printf("Empty file name\n");
    shmdt(msg);
    return 1;
  }

  msg->segment = MSG_FILENAME;
  if (sem_change(semid, CLIENT_TO_SERVER, 1) < 0)
  {
    perror("Client: semop");
    shmdt(msg);
    return 1;
  }
  printf("\nClient: waiting for server...\n");

  while (1)
  {
    if (sem_change(semid, SERVER_TO_CLIENT, -1) < 0)
    {
      perror("Client: semop");
      shmdt(msg);
      return 1;
    }

    if (msg->segment > 0)
    {
      fwrite(msg->buff, 1, (size_t)msg->segment, stdout);
      fflush(stdout);
      sem_change(semid, CLIENT_TO_SERVER, 1);
    }
    else if (msg->segment == MSG_ERROR)
    {
      printf("\nServer error: %s\n", msg->buff);
      sem_change(semid, CLIENT_TO_SERVER, 1);
      break;
    }
    else if (msg->segment == MSG_EOF)
    {
      sem_change(semid, CLIENT_TO_SERVER, 1);
      break;
    }
  }

  shmdt(msg);
  printf("\nClient: finished\n");

  return 0;
}
