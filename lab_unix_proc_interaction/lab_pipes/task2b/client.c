#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#define MAXLINE 4096

#define FIFO1 "/tmp/client_to_server"
#define FIFO2 "/tmp/server_to_client"

int client(int readfd, int writefd);

int write_all(int fd, const char * buf, size_t len)
{
  while (len > 0)
  {
    ssize_t n = write(fd, buf, len);

    if (n < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }

      return -1;
    }

    if (n == 0)
    {
      return -1;
    }

    buf += n;
    len -= n;
  }

  return 0;
}

int main(void)
{
  int readfd, writefd;

  writefd = open(FIFO1, O_WRONLY);
  if (writefd < 0)
  {
    perror("Client: open client_to_server");
    return 1;
  }

  readfd = open(FIFO2, O_RDONLY);
  if (readfd < 0)
  {
    perror("Client: open server_to_client");
    close(writefd);
    return 1;
  }

  return client(readfd, writefd);
}

int client(int readfd, int writefd)
{
  char buff[MAXLINE];
  ssize_t n;
  size_t len;

  printf("Client: Enter file name: ");
  fflush(stdout);

  if (fgets(buff, sizeof(buff), stdin) == NULL)
  {
    close(writefd);
    close(readfd);
    return 1;
  }

  len = strlen(buff);

  if (len > 0 && buff[len - 1] == '\n')
  {
    len--;
  }

  if (write_all(writefd, buff, len) < 0)
  {
    perror("Client: write");
    close(writefd);
    close(readfd);
    return 1;
  }

  close(writefd);

  printf("Client: Waiting for server response...\n");

  while ((n = read(readfd, buff, sizeof(buff))) > 0)
  {
    if (write_all(STDOUT_FILENO, buff, n) < 0)
    {
      perror("Client: output");
      close(readfd);
      return 1;
    }
  }

  if (n < 0)
  {
    perror("Client: read");
  }

  close(readfd);

  return n < 0 ? 1 : 0;
}
