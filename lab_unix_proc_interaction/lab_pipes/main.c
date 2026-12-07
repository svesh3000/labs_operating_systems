#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAXLINE 4096

int client(int readfd, int writefd);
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

    buf += n;
    len -= n;
  }

  return 0;
}

int main(void)
{
  int pipe1[2], pipe2[2];
  pid_t childpid;

  if (pipe(pipe1) < 0)
  {
    perror("pipe1");
    return 1;
  }

  if (pipe(pipe2) < 0)
  {
    perror("pipe2");
    close(pipe1[0]);
    close(pipe1[1]);
    return 1;
  }

  childpid = fork();

  if (childpid < 0)
  {
    perror("fork");
    close(pipe1[0]);
    close(pipe1[1]);
    close(pipe2[0]);
    close(pipe2[1]);
    return 1;
  }

  if (childpid == 0)
  {
    close(pipe1[1]);
    close(pipe2[0]);

    server(pipe1[0], pipe2[1]);

    exit(0);
  }

  close(pipe1[0]);
  close(pipe2[1]);

  client(pipe2[0], pipe1[1]);

  waitpid(childpid, NULL, 0);

  return 0;
}

int client(int readfd, int writefd)
{
  char buff[MAXLINE];
  ssize_t n;
  size_t len;

  printf("Client: Enter file name: ");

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
    snprintf(errorMessage, sizeof(errorMessage), "Server: Cannot open file '%s': %s\n", filename, strerror(errno));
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
