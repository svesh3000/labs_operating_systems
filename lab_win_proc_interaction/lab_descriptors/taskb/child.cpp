#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

int communicate(HANDLE hEvent, const char * name)
{
  while (TRUE)
  {
    if (WaitForSingleObject(hEvent, INFINITE) != WAIT_OBJECT_0)
    {
      printf("Wait failed: %lu\n", GetLastError());
      return 1;
    }

    printf("\n[%s] My turn!\n", name);

    char str[200];

    while (TRUE)
    {
      printf("[%s] Enter message (next/exit): ", name);
      fflush(stdout);

      if (fgets(str, sizeof(str), stdin) == NULL)
      {
        SetEvent(hEvent);
        return 0;
      }

      str[strcspn(str, "\r\n")] = '\0';

      if (strcmp(str, "next") == 0)
      {
        printf("[%s] Passing control...\n", name);
        SetEvent(hEvent);
        break;
      }

      if (strcmp(str, "exit") == 0)
      {
        printf("[%s] Exiting...\n", name);
        SetEvent(hEvent);
        return 0;
      }

      printf("[%s] Received: %s\n", name, str);
    }
  }
}

int main(int argc, char * argv[])
{
  if (argc != 2)
  {
    printf("Invalid parameter!\n");
    return 1;
  }

  HANDLE hEvent = (HANDLE)(uintptr_t)strtoull(argv[1], NULL, 10);

  if (hEvent == NULL)
  {
    printf("Invalid event handle\n");
    return 1;
  }

  int result = communicate(hEvent, "Child");

  CloseHandle(hEvent);

  return result;
}
