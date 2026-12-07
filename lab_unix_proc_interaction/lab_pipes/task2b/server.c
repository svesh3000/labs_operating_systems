#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define MAXLINE 4096

#define FIFO1 "/tmp/client_to_server"
#define FIFO2 "/tmp/server_to_client"

int server(int readfd, int writefd);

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

  if (mkfifo(FIFO1, 0666) < 0 && errno != EEXIST)
  {
    perror("mkfifo client_to_server");
    return 1;
  }

  if (mkfifo(FIFO2, 0666) < 0 && errno != EEXIST)
  {
    perror("mkfifo server_to_client");
    return 1;
  }

  printf("Server: Waiting for client...\n");

  readfd = open(FIFO1, O_RDONLY);
  if (readfd < 0)
  {
    perror("Server: open client_to_server");
    return 1;
  }

  writefd = open(FIFO2, O_WRONLY);
  if (writefd < 0)
  {
    perror("Server: open server_to_client");
    close(readfd);
    return 1;
  }

  return server(readfd, writefd);
}

int server(int readfd, int writefd)
{
  char filename[MAXLINE];
  char buff[MAXLINE];
  char errorMessage[MAXLINE];

  size_t len = 0;
  ssize_t n;
  int fd;

  printf("Server: Waiting for file name...\n");

  while ((n = read(readfd, buff, sizeof(buff))) > 0)
  {
    if (len + (size_t)n >= sizeof(filename))
    {
      const char * msg = "Server: File name is too long\n";
      write_all(writefd, msg, strlen(msg));
      close(readfd);
      close(writefd);
      return 1;
    }

    memcpy(filename + len, buff, n);
    len += n;
  }

  close(readfd);

  if (n < 0)
  {
    const char * msg = "Server: Error reading file name\n";
    write_all(writefd, msg, strlen(msg));
    close(writefd);
    return 1;
  }

  filename[len] = '\0';

  printf("Server: Received file name: %s\n", filename);

  fd = open(filename, O_RDONLY);
  if (fd < 0)
  {
    snprintf(errorMessage, sizeof(errorMessage), "Server: Cannot open file '%.4000s': %s\n", filename, strerror(errno));

    write_all(writefd, errorMessage, strlen(errorMessage));
    close(writefd);
    return 0;
  }

  printf("Server: File opened successfully\n");

  while ((n = read(fd, buff, sizeof(buff))) > 0)
  {
    if (write_all(writefd, buff, n) < 0)
    {
      perror("Server: write");
      break;
    }
  }

  if (n < 0)
  {
    perror("Server: read");
  }

  close(fd);
  close(writefd);

  printf("Server: Finished\n");

  return 0;
}
