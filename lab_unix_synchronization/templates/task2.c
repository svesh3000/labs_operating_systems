struct
{
  int buff[NBUFF];
  sem_t *mutex, *nempty, *nstored;
} shared;
void *produce(void *), *consume(void *);
19 int main(int argc, char ** argv)
{
  pthread_t tid_produce, tid_consume;
  // создание трех семафоров
  shared.mutex = …;
  shared.nempty = ;
  shared.nstored = ;
  Pthread_create(tid_produce, NULL);
  Pthread_create(tid_consume, NULL);
  Pthread_join(tid_produce, NULL);
  Pthread_join(tid_consume, NULL);
  Sem_unlink(…);
  Sem_unlink(…);
  Sem_unlink(…);
  exit(0);
}
void * produce(void * arg)
{
  int i;
  for (i = 0; i < nitems; i++)
  {
    Sem_wait(shared.nempty);
    Sem_wait(shared.mutex);
    // помещаем i в циклический буфер
    Sem_post(shared.mutex);
    Sem_post(shared.nstored);
  }
  return NULL;
}
void * consume(void * arg)
{
  int i;
  for (i = 0; i < nitems; i++)
  {
    Sem_wait(shared.nstored);
    Sem_wait(shared.mutex);
    // ожидаем появления объекта в буфере
    Sem_post(shared.mutex);
    Sem_post(shared.nempty);
  }
  return NULL;
}
