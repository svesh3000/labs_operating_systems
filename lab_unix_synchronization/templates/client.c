#include <stdio.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <unistd.h>
#include "shmem.h"

int main()
{
  Message * msgptr;
  key_t key;
  int shmid, semid;
  // получение ключа
  if ((key = ftok("./test.txt", 'A')) < 0)
  {
    printf("Client: can't get a key\n");
    return 1;
  }
  // получение доступа к разделяемой памяти
  if ((shmid = shmget(key, sizeof(Message), 0)) < 0)
  {
    printf("Client: access denied\n");
    return 1;
  }
  // присоединение разделяемой памяти
  if ((msgptr = (Message *)shmat(shmid, NULL, 0)) == (void *)-1)
  {
    printf("Client : error of joining\n");
    return 1;
  }
  // получение доступа к семафору
  if ((semid = semget(key, 2, PERM)) < 0)
  {
    printf("Client: access denied\n");
    return 1;
  }
  // блокировка разделяемой памяти
  if (semop(semid, &mem_lock[0], 2) < 0)
  {
    printf("Client : can't execute a operation\n");
    return 1;
  }
  // уведомление сервера о начале работы
  if (semop(semid, &proc_start[0], 1) < 0)
  {
    printf("Client : can't execute a operation\n");
    return 1;
  }
  // запись сообщения в разделяемую память
  sprintf(msgptr->buff, "Message from client with PID = %d\n", getpid());
  // освобождение ресурса
  if (semop(semid, &mem_unlock[0], 1) < 0)
  {
    printf("Client: can't execute an operation\n");
    return 1;
  }
  // ожидание завершения работы сервера с разделяемой памятью
  if (semop(semid, &mem_lock[0], 2) < 0)
  {
    printf("Client: can't execute an operation\n");
    return 1;
  }
  // чтение сообщения из разделяемой памяти
  printf("Client: read message\n%s", msgptr->buff);
  // освобождение разделяемой памяти
  if (semop(semid, &mem_unlock[0], 1) < 0)
  {
    printf("Client: can't execute an operation\n");
    return 1;
  }
  // отключение от области разделяемой памяти
  if (shmdt(msgptr) < 0)
  {
    printf("Client: error\n");
    return 1;
  }
}

