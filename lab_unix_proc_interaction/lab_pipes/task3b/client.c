#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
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

int client(int readfd, int writefd);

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
  Request request = {0};
  Response response = {0};

  char buff[MAXLINE];
  size_t len;

  printf("Client: Enter file name: ");
  fflush(stdout);

  if (fgets(request.filename, sizeof(request.filename), stdin) == NULL)
  {
    close(writefd);
    close(readfd);
    return 1;
  }

  len = strlen(request.filename);

  if (len > 0 && request.filename[len - 1] == '\n')
  {
    request.filename[len - 1] = '\0';
  }

  if (write_all(writefd, &request, sizeof(request)) < 0)
  {
    perror("Client: write request");
    close(writefd);
    close(readfd);
    return 1;
  }

  close(writefd);

  printf("Client: Waiting for server response...\n");

  int result = read_all(readfd, &response, sizeof(response));

  if (result != 1)
  {
    fprintf(stderr, "Client: Cannot receive response\n");
    close(readfd);
    return 1;
  }

  if (response.status != 0)
  {
    printf("%s\n", response.message);
    close(readfd);
    return 1;
  }

  printf("%s\n", response.message);
  printf("Client: Receiving %llu bytes...\n", (unsigned long long)response.file_size);

  uint64_t remaining = response.file_size;

  while (remaining > 0)
  {
    size_t chunk = remaining < sizeof(buff) ? (size_t)remaining : sizeof(buff);

    result = read_all(readfd, buff, chunk);

    if (result != 1)
    {
      fprintf(stderr, "Client: Incomplete file received\n");
      close(readfd);
      return 1;
    }

    if (write_all(STDOUT_FILENO, buff, chunk) < 0)
    {
      perror("Client: output");
      close(readfd);
      return 1;
    }

    remaining -= chunk;
  }

  close(readfd);

  printf("\nClient: Finished\n");

  return 0;
}
