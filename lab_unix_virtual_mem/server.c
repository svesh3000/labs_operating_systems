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
    perror("Server: ftok");
    return 1;
  }

  int shmid = shmget(key, sizeof(Message), PERM | IPC_CREAT);
  if (shmid < 0)
  {
    perror("Server: shmget");
    return 1;
  }

  Message * msg = (Message *)shmat(shmid, NULL, 0);
  if (msg == (void *)-1)
  {
    perror("Server: shmat");
    shmctl(shmid, IPC_RMID, NULL);
    return 1;
  }

  int semid = semget(key, 2, PERM | IPC_CREAT);
  if (semid < 0)
  {
    perror("Server: semget");
    shmdt(msg);
    shmctl(shmid, IPC_RMID, NULL);
    return 1;
  }

  semctl(semid, CLIENT_TO_SERVER, SETVAL, 0);
  semctl(semid, SERVER_TO_CLIENT, SETVAL, 0);

  printf("Server: waiting for client...\n");

  if (sem_change(semid, CLIENT_TO_SERVER, -1) < 0)
  {
    perror("Server: semop");
    goto cleanup;
  }

  msg->buff[MAXBUFF - 1] = '\0';
  printf("Server: received file name: %s\n", msg->buff);

  FILE * fp = fopen(msg->buff, "rb");
  int status = 1;
  if (fp == NULL)
  {
    msg->segment = MSG_ERROR;
    snprintf(msg->buff, MAXBUFF, "Cannot open file: %s", strerror(errno));

    sem_change(semid, SERVER_TO_CLIENT, 1);
    sem_change(semid, CLIENT_TO_SERVER, -1);

    status = 0;
    goto cleanup;
  }

  printf("Server: file opened successfully\n");

  size_t n;
  while ((n = fread(msg->buff, 1, MAXBUFF, fp)) > 0)
  {
    msg->segment = (int)n;

    if (sem_change(semid, SERVER_TO_CLIENT, 1) < 0)
    {
      perror("Server: send data");
      goto cleanup;
    }

    if (sem_change(semid, CLIENT_TO_SERVER, -1) < 0)
    {
      perror("Server: wait client");
      goto cleanup;
    }
  }

  if (ferror(fp))
  {
    msg->segment = MSG_ERROR;
    snprintf(msg->buff, MAXBUFF, "Error reading file");
  }
  else
  {
    msg->segment = MSG_EOF;
  }

  sem_change(semid, SERVER_TO_CLIENT, 1);
  sem_change(semid, CLIENT_TO_SERVER, -1);

  printf("Server: transfer completed\n");

  status = 0;

cleanup:

  if (fp != NULL)
  {
    fclose(fp);
  }

  shmdt(msg);

  shmctl(shmid, IPC_RMID, NULL);
  semctl(semid, 0, IPC_RMID);

  return status;
}
