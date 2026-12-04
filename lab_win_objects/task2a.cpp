#define _WIN32_WINNT 0x0400

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define SECOND 10000000LL

int main(int argc, char * argv[])
{
  if (argc != 3)
  {
    printf("Usage: main.exe <N> <K>\n");
    return 1;
  }

  int n = atoi(argv[1]);
  int seconds = atoi(argv[2]);

  if (n <= 0 || n >= MAXIMUM_WAIT_OBJECTS || seconds <= 0)
  {
    printf("Invalid arguments\n");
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

  HANDLE hProcesses[MAXIMUM_WAIT_OBJECTS];
  int processCount = 0;
  printf("Starting %d clients...\n", n);
  for (int i = 0; i < n; i++)
  {
    STARTUPINFOA si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    char commandLine[MAX_PATH];
    sprintf_s(commandLine, sizeof(commandLine), "client.exe %d", i);

    if (!CreateProcessA(NULL, commandLine, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
    {
      printf("CreateProcess failed: %lu\n", GetLastError());
      continue;
    }

    printf("[Main] Created client %d, PID = %lu\n", i, pi.dwProcessId);
    hProcesses[processCount++] = pi.hProcess;
    CloseHandle(pi.hThread);
  }

  printf("[Main] Waiting for clients or timer...\n");
  while (processCount > 0)
  {
    HANDLE waitHandles[MAXIMUM_WAIT_OBJECTS];

    for (int i = 0; i < processCount; i++)
    {
      waitHandles[i] = hProcesses[i];
    }

    waitHandles[processCount] = wTimer;
    DWORD result = WaitForMultipleObjects(processCount + 1, waitHandles, FALSE, INFINITE);
    if (result == WAIT_OBJECT_0 + processCount)
    {
      printf("[Main] Time limit reached\n");
      break;
    }

    if (result >= WAIT_OBJECT_0 && result < WAIT_OBJECT_0 + processCount)
    {
      int index = result - WAIT_OBJECT_0;
      printf("[Main] Client process finished\n");
      CloseHandle(hProcesses[index]);
      hProcesses[index] = hProcesses[processCount - 1];
      processCount--;
    }
    else
    {
      printf("[Main] Wait failed: %lu\n", GetLastError());
      break;
    }
  }

  if (processCount == 0)
  {
    printf("[Main] All clients finished. Waiting for timer...\n");
    WaitForSingleObject(wTimer, INFINITE);
  }

  for (int i = 0; i < processCount; i++)
  {
    printf("[Main] Terminating client process...\n");
    TerminateProcess(hProcesses[i], 1);
    WaitForSingleObject(hProcesses[i], INFINITE);
    CloseHandle(hProcesses[i]);
  }

  CloseHandle(wTimer);
  printf("[Main] Program finished\n");

  return 0;
}
