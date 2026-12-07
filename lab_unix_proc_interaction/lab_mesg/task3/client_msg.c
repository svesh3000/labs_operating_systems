#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/types.h>
#include <unistd.h>

#define MQ_KEY1 1234L
#define MQ_KEY2 2345L
#define MAXMESGDATA 4096

struct mymesg
{
  long mesg_len;
  long mesg_type;
  char mesg_data[MAXMESGDATA];
};

int client(int readid, int writeid);
ssize_t mesg_send(int id, struct mymesg * mptr);
ssize_t mesg_recv(int id, struct mymesg * mptr);

int main(void)
{
  int readid, writeid;

  if ((writeid = msgget(MQ_KEY1, 0666)) < 0)
  {
    perror("Client: msgget MQ_KEY1");
    return 1;
  }

  printf("Client: writeid=%d\n", writeid);

  if ((readid = msgget(MQ_KEY2, 0666)) < 0)
  {
    perror("Client: msgget MQ_KEY2");
    return 1;
  }

  printf("Client: readid=%d\n", readid);
  client(readid, writeid);

  if (msgctl(readid, IPC_RMID, NULL) < 0)
  {
    perror("Client: msgctl readid");
    return 1;
  }

  if (msgctl(writeid, IPC_RMID, NULL) < 0)
  {
    perror("Client: msgctl writeid");
    return 1;
  }

  return 0;
}

int client(int readid, int writeid)
{
  size_t len;
  ssize_t n;
  struct mymesg ourmesg = {0};

  printf("Client: readid=%d writeid=%d\n", readid, writeid);

  printf("Input file name, please:\n");
  if (fgets(ourmesg.mesg_data, MAXMESGDATA, stdin) == NULL)
  {
    printf("Client: input error\n");
    return 1;
  }

  len = strlen(ourmesg.mesg_data);
  if (len > 0 && ourmesg.mesg_data[len - 1] == '\n')
  {
    ourmesg.mesg_data[--len] = '\0';
  }

  if (len == 0)
  {
    printf("Client: empty file name\n");
    return 1;
  }

  ourmesg.mesg_len = (long)len;
  ourmesg.mesg_type = 1;
  printf("Client: %s\n", ourmesg.mesg_data);

  if (mesg_send(writeid, &ourmesg) < 0)
  {
    perror("Client: msgsnd");
    return 1;
  }

  printf("Client: before recv!\n");
  printf("Client: file content:\n");
  fflush(stdout);

  ourmesg.mesg_type = 1;
  while ((n = mesg_recv(readid, &ourmesg)) > 0)
  {
    size_t written = 0;

    while (written < (size_t)n)
    {
      ssize_t k = write(STDOUT_FILENO, ourmesg.mesg_data + written, (size_t)n - written);

      if (k < 0 && errno == EINTR)
      {
        continue;
      }

      if (k <= 0)
      {
        perror("Client: write");
        return 1;
      }

      written += (size_t)k;
    }
  }

  if (n < 0)
  {
    perror("Client: msgrcv");
    return 1;
  }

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
