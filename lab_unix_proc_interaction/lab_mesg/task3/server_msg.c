#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>

#define MQ_KEY1 1234L
#define MQ_KEY2 2345L
#define MAXMESGDATA 4096

struct mymesg
{
  long mesg_len;
  long mesg_type;
  char mesg_data[MAXMESGDATA];
};

int server(int readid, int writeid);
ssize_t mesg_send(int id, struct mymesg * mptr);
ssize_t mesg_recv(int id, struct mymesg * mptr);

int main(void)
{
  int readid, writeid;

  printf("Server: HELLO!\n");

  if ((readid = msgget(MQ_KEY1, 0666 | IPC_CREAT)) < 0)
  {
    perror("Server: msgget MQ_KEY1");
    return 1;
  }

  printf("Server: readid=%d\n", readid);

  if ((writeid = msgget(MQ_KEY2, 0666 | IPC_CREAT)) < 0)
  {
    perror("Server: msgget MQ_KEY2");
    msgctl(readid, IPC_RMID, NULL);
    return 1;
  }

  printf("Server: writeid=%d\n", writeid);
  server(readid, writeid);

  return 0;
}

int server(int readid, int writeid)
{
  FILE * fp;
  ssize_t n;
  struct mymesg ourmesg = {0};

  printf("Server: readid=%d writeid=%d\n", readid, writeid);

  ourmesg.mesg_type = 1;
  n = mesg_recv(readid, &ourmesg);
  if (n <= 0 || n >= MAXMESGDATA)
  {
    printf("Server: can not read file name\n");
    ourmesg.mesg_len = 0;
    mesg_send(writeid, &ourmesg);
    return 1;
  }

  ourmesg.mesg_data[n] = '\0';
  printf("Server: file name %s\n", ourmesg.mesg_data);

  fp = fopen(ourmesg.mesg_data, "r");
  if (fp == NULL)
  {
    perror("Server: fopen");
    ourmesg.mesg_len = 0;
    mesg_send(writeid, &ourmesg);
    return 1;
  }

  printf("Server: %s is opened\n", ourmesg.mesg_data);

  while (fgets(ourmesg.mesg_data, MAXMESGDATA, fp) != NULL)
  {
    ourmesg.mesg_len = (long)strlen(ourmesg.mesg_data);
    ourmesg.mesg_type = 1;
    printf("Server: %s", ourmesg.mesg_data);
    if (mesg_send(writeid, &ourmesg) < 0)
    {
      perror("Server: msgsnd");
      fclose(fp);
      return 1;
    }
  }

  if (ferror(fp))
  {
    perror("Server: file reading");
    fclose(fp);
    ourmesg.mesg_len = 0;
    mesg_send(writeid, &ourmesg);
    return 1;
  }

  fclose(fp);

  ourmesg.mesg_len = 0;
  ourmesg.mesg_type = 1;

  if (mesg_send(writeid, &ourmesg) < 0)
  {
    perror("Server: sending end marker");
    return 1;
  }

  printf("Server: transfer completed\n");

  return 0;
}

ssize_t mesg_send(int id, struct mymesg * mptr)
{
  if (mptr->mesg_len < 0 || mptr->mesg_len > MAXMESGDATA)
  {
    errno = EINVAL;
    return -1;
  }

  return msgsnd(id, &(mptr->mesg_type), (size_t)mptr->mesg_len, 0);
}

ssize_t mesg_recv(int id, struct mymesg * mptr)
{
  ssize_t n;

  n = msgrcv(id, &(mptr->mesg_type), MAXMESGDATA, mptr->mesg_type, 0);

  if (n >= 0)
  {
    mptr->mesg_len = n;
  }

  return n;
}
