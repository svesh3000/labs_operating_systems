#include <stdint.h>
#include <stdio.h>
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

int main()
{
  HANDLE hEvent = CreateEventA(NULL, FALSE, TRUE, NULL);
  if (hEvent == NULL)
  {
    printf("CreateEvent failed: %lu\n", GetLastError());
    return 1;
  }

  SECURITY_ATTRIBUTES sa = {};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;
  HANDLE hReadPipe, hWritePipe;
  if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0))
  {
    printf("CreatePipe failed: %lu\n", GetLastError());
    CloseHandle(hEvent);
    return 1;
  }

  if (!SetHandleInformation(hWritePipe, HANDLE_FLAG_INHERIT, 0))
  {
    printf("SetHandleInformation failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    CloseHandle(hEvent);
    return 1;
  }

  char childPath[MAX_PATH];
  DWORD pathLength = GetFullPathNameA("child.exe", MAX_PATH, childPath, NULL);
  if (pathLength == 0 || pathLength >= MAX_PATH)
  {
    printf("GetFullPathName failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    CloseHandle(hEvent);
    return 1;
  }

  char commandLine[MAX_PATH + 40];
  snprintf(commandLine, sizeof(commandLine), "\"%s\" %llu", childPath, (unsigned long long)(uintptr_t)hReadPipe);
  STARTUPINFOA si = {};
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
  si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

  PROCESS_INFORMATION pi = {};
  if (!CreateProcessA(childPath, commandLine, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
  {
    printf("CreateProcess failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    CloseHandle(hEvent);
    return 1;
  }
  printf("[Parent] Child process created\n");
  CloseHandle(pi.hThread);
  CloseHandle(hReadPipe);

  HANDLE hChildEvent = NULL;
  if (!DuplicateHandle(GetCurrentProcess(), hEvent, pi.hProcess, &hChildEvent, 0, FALSE, DUPLICATE_SAME_ACCESS))
  {
    printf("DuplicateHandle failed: %lu\n", GetLastError());
    CloseHandle(hWritePipe);
    TerminateProcess(pi.hProcess, 1);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(hEvent);
    return 1;
  }

  char handleValue[32];
  snprintf(handleValue, sizeof(handleValue), "%llu", (unsigned long long)(uintptr_t)hChildEvent);
  DWORD bytesWritten;
  if (!WriteFile(hWritePipe, handleValue, (DWORD)strlen(handleValue) + 1, &bytesWritten, NULL))
  {
    printf("WriteFile failed: %lu\n", GetLastError());
    CloseHandle(hWritePipe);
    TerminateProcess(pi.hProcess, 1);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(hEvent);
    return 1;
  }
  CloseHandle(hWritePipe);

  printf("[Parent] Event handle duplicated\n");

  int result = communicate(hEvent, "Parent");

  WaitForSingleObject(pi.hProcess, INFINITE);

  CloseHandle(pi.hProcess);
  CloseHandle(hEvent);

  return result;
}
