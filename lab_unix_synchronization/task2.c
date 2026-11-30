#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define NBUFF 5

typedef struct
{
  int buff[NBUFF];
  sem_t *mutex, *nempty, *nstored;
} Shared;

void *produce(void *), *consume(void *);

Shared * shared;

int main(int argc, char ** argv)
{
  pthread_t tid_produce, tid_consume;
  shared = (Shared *)malloc(sizeof(Shared));

  shared->mutex = sem_open("/mutex", O_CREAT, 0666, 1);
  shared->nempty = sem_open("/nempty", O_CREAT, 0666, NBUFF);
  shared->nstored = sem_open("/nstored", O_CREAT, 0666, 0);

  printf("Input nitems: ");
  int nitems;
  scanf("%d", &nitems);
  pthread_create(&tid_produce, NULL, produce, &nitems);
  pthread_create(&tid_consume, NULL, consume, &nitems);
  pthread_join(tid_produce, NULL);
  pthread_join(tid_consume, NULL);

  sem_close(shared->mutex);
  sem_close(shared->nempty);
  sem_close(shared->nstored);

  sem_unlink("/mutex");
  sem_unlink("/nempty");
  sem_unlink("/nstored");
}

void * produce(void * arg)
{
  int nitems = *(int *)arg;
  for (int i = 0; i < nitems; i++)
  {
    sem_wait(shared->nempty);
    sem_wait(shared->mutex);
    shared->buff[i % NBUFF] = i;
    printf("Producer: input item %d into %d\n", i, i % NBUFF);
    sem_post(shared->mutex);
    sem_post(shared->nstored);
  }
  return NULL;
}

void * consume(void * arg)
{
  int nitems = *(int *)arg;
  for (int i = 0; i < nitems; i++)
  {
    sem_wait(shared->nstored);
    sem_wait(shared->mutex);
    int item = shared->buff[i % NBUFF];
    shared->buff[i % NBUFF] = -1;
    printf("Consumer: get item %d from %d\n", item, i % NBUFF);
    sem_post(shared->mutex);
    sem_post(shared->nempty);
  }
  return NULL;
}
