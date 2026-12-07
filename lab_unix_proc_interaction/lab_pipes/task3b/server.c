#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define MAXLINE 4096

#define FIFO1 "/tmp/client_to_server"
#define FIFO2 "/tmp/server_to_client"

typedef struct
{
  char filename[MAXLINE];
} Request;

typedef struct
{
  int32_t status;
  uint64_t file_size;
  char message[256];
} Response;

int server(int readfd, int writefd);

int write_all(int fd, const void * buf, size_t len)
{
  const char * ptr = (const char *)buf;

  while (len > 0)
  {
    ssize_t n = write(fd, ptr, len);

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

    ptr += n;
    len -= n;
  }

  return 0;
}

int read_all(int fd, void * buf, size_t len)
{
  char * ptr = (char *)buf;

  while (len > 0)
  {
    ssize_t n = read(fd, ptr, len);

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
      return 0;
    }

    ptr += n;
    len -= n;
  }

  return 1;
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
  Request request = {0};
  Response response = {0};

  struct stat fileInfo;
  char buff[MAXLINE];

  ssize_t n;
  int fd;

  printf("Server: Waiting for request...\n");

  int result = read_all(readfd, &request, sizeof(request));
  close(readfd);

  if (result != 1)
  {
    response.status = 1;
    snprintf(response.message, sizeof(response.message), "Server: Invalid request");

    write_all(writefd, &response, sizeof(response));
    close(writefd);
    return 1;
  }

  request.filename[MAXLINE - 1] = '\0';

  printf("Server: Received file name: %s\n", request.filename);

  fd = open(request.filename, O_RDONLY);

  if (fd < 0)
  {
    response.status = 1;
    snprintf(response.message, sizeof(response.message), "Server: Cannot open file: %.200s", strerror(errno));

    write_all(writefd, &response, sizeof(response));
    close(writefd);
    return 0;
  }

  if (fstat(fd, &fileInfo) < 0 || fileInfo.st_size < 0)
  {
    response.status = 1;
    snprintf(response.message, sizeof(response.message), "Server: Cannot get file size");

    write_all(writefd, &response, sizeof(response));
    close(fd);
    close(writefd);
    return 1;
  }

  response.status = 0;
  response.file_size = (uint64_t)fileInfo.st_size;
  snprintf(response.message, sizeof(response.message), "File opened successfully");

  if (write_all(writefd, &response, sizeof(response)) < 0)
  {
    perror("Server: write response");
    close(fd);
    close(writefd);
    return 1;
  }

  printf("Server: File opened successfully\n");
  printf("Server: File size: %llu bytes\n", (unsigned long long)response.file_size);

  uint64_t remaining = response.file_size;

  while (remaining > 0)
  {
    size_t chunk = remaining < sizeof(buff) ? (size_t)remaining : sizeof(buff);

    n = read(fd, buff, chunk);

    if (n < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }

      perror("Server: read");
      break;
    }

    if (n == 0)
    {
      break;
    }

    if (write_all(writefd, buff, (size_t)n) < 0)
    {
      perror("Server: write");
      break;
    }

    remaining -= (uint64_t)n;
  }

  close(fd);
  close(writefd);

  printf("Server: Finished\n");

  return remaining == 0 ? 0 : 1;
}
