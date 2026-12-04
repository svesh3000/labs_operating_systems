#define _WIN32_WINNT 0x0400

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define SECOND 10000000LL

int main(int argc, char * argv[])
{
  if (argc != 2)
  {
    printf("Usage: program.exe <seconds>\n");
    return 1;
  }

  int seconds = atoi(argv[1]);
  if (seconds <= 0)
  {
    printf("Interval must be positive\n");
    return 1;
  }

  HANDLE wTimer = CreateWaitableTimer(NULL, FALSE, NULL);
  if (wTimer == NULL)
  {
    printf("CreateWaitableTimer failed: %lu\n", GetLastError());
    return 1;
  }

  LARGE_INTEGER quitTime;
  quitTime.QuadPart = -(LONGLONG)seconds * SECOND;
  if (!SetWaitableTimer(wTimer, &quitTime, 0, NULL, NULL, FALSE))
  {
    printf("SetWaitableTimer failed: %lu\n", GetLastError());
    CloseHandle(wTimer);
    return 1;
  }

  SYSTEMTIME now;
  GetLocalTime(&now);
  printf("Local time before waiting: %02d:%02d:%02d\n", now.wHour, now.wMinute, now.wSecond);

  printf("Waiting for %d seconds...\n", seconds);
  DWORD dw = WaitForSingleObject(wTimer, INFINITE);
  switch (dw)
  {
  case WAIT_OBJECT_0:
    printf("Base thread wake up\n");
    break;

  case WAIT_FAILED:
    printf("Wait failed: %lu\n", GetLastError());
    CloseHandle(wTimer);
    return 1;

  default:
    printf("Unexpected wait result\n");
    CloseHandle(wTimer);
    return 1;
  }

  printf("Waitable Timer sent signal\n");
  GetLocalTime(&now);
  printf("Local time after waiting: %02d:%02d:%02d\n", now.wHour, now.wMinute, now.wSecond);
  CloseHandle(wTimer);

  return 0;
}
