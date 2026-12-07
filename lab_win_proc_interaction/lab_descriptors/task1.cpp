#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(int argc, char * argv[])
{
  if (argc != 2)
  {
    printf("Invalid parameter!\n");
    return 1;
  }

  const char * name = argv[1];

  SetLastError(ERROR_SUCCESS);
  HANDLE hEvent = CreateEventA(NULL, FALSE, TRUE, "Local\\exclusive_speech_event");
  if (hEvent == NULL)
  {
    printf("CreateEvent failed: %lu\n", GetLastError());
    return 1;
  }

  if (GetLastError() == ERROR_ALREADY_EXISTS)
  {
    printf("[%s] Event was opened\n", name);
  }
  else
  {
    printf("[%s] Event was created\n", name);
  }

  while (TRUE)
  {
    if (WaitForSingleObject(hEvent, INFINITE) != WAIT_OBJECT_0)
    {
      printf("Wait failed: %lu\n", GetLastError());
      CloseHandle(hEvent);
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
        CloseHandle(hEvent);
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
        CloseHandle(hEvent);
        return 0;
      }

      printf("[%s] Received: %s\n", name, str);
    }
  }

  CloseHandle(hEvent);
  return 0;
}
