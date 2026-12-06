#include <stdio.h>
#include <string.h>
#include <windows.h>

bool writeAll(HANDLE hOutput, const BYTE * buffer, DWORD size)
{
  DWORD totalWritten = 0;
  DWORD bytesWritten;

  while (totalWritten < size)
  {
    if (!WriteFile(hOutput, buffer + totalWritten, size - totalWritten, &bytesWritten, NULL) || bytesWritten == 0)
    {
      return false;
    }

    totalWritten += bytesWritten;
  }

  return true;
}

int main()
{
  SECURITY_ATTRIBUTES sa = {};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;

  HANDLE hRequestRead, hRequestWrite;
  HANDLE hResponseRead, hResponseWrite;

  if (!CreatePipe(&hRequestRead, &hRequestWrite, &sa, 0))
  {
    printf("Request CreatePipe failed: %lu\n", GetLastError());
    return 1;
  }

  if (!CreatePipe(&hResponseRead, &hResponseWrite, &sa, 0))
  {
    printf("Response CreatePipe failed: %lu\n", GetLastError());
    CloseHandle(hRequestRead);
    CloseHandle(hRequestWrite);
    return 1;
  }

  SetHandleInformation(hRequestWrite, HANDLE_FLAG_INHERIT, 0);
  SetHandleInformation(hResponseRead, HANDLE_FLAG_INHERIT, 0);

  char serverPath[MAX_PATH];
  DWORD pathLength = GetFullPathNameA("server.exe", MAX_PATH, serverPath, NULL);
  if (pathLength == 0 || pathLength >= MAX_PATH)
  {
    printf("GetFullPathName failed: %lu\n", GetLastError());
    CloseHandle(hRequestRead);
    CloseHandle(hRequestWrite);
    CloseHandle(hResponseRead);
    CloseHandle(hResponseWrite);
    return 1;
  }

  char commandLine[MAX_PATH + 2];
  snprintf(commandLine, sizeof(commandLine), "\"%s\"", serverPath);

  STARTUPINFOA serverInfo = {};
  serverInfo.cb = sizeof(serverInfo);
  serverInfo.dwFlags = STARTF_USESTDHANDLES;
  serverInfo.hStdInput = hRequestRead;
  serverInfo.hStdOutput = hResponseWrite;
  serverInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);

  PROCESS_INFORMATION serverProcess = {};

  if (!CreateProcessA(serverPath, commandLine, NULL, NULL, TRUE, 0, NULL, NULL, &serverInfo, &serverProcess))
  {
    printf("Server CreateProcess failed: %lu\n", GetLastError());
    CloseHandle(hRequestRead);
    CloseHandle(hRequestWrite);
    CloseHandle(hResponseRead);
    CloseHandle(hResponseWrite);
    return 1;
  }
  printf("[Client] Server process created\n");
  CloseHandle(serverProcess.hThread);
  CloseHandle(hRequestRead);
  CloseHandle(hResponseWrite);

  char fileName[MAX_PATH];
  printf("Enter full file name: ");
  fflush(stdout);
  if (fgets(fileName, sizeof(fileName), stdin) == NULL)
  {
    printf("Failed to read file name\n");
    CloseHandle(hRequestWrite);
    CloseHandle(hResponseRead);
    TerminateProcess(serverProcess.hProcess, 1);
    WaitForSingleObject(serverProcess.hProcess, INFINITE);
    CloseHandle(serverProcess.hProcess);
    return 1;
  }

  fileName[strcspn(fileName, "\r\n")] = '\0';

  if (strlen(fileName) == 0)
  {
    printf("File name is empty\n");
    CloseHandle(hRequestWrite);
    CloseHandle(hResponseRead);
    TerminateProcess(serverProcess.hProcess, 1);
    WaitForSingleObject(serverProcess.hProcess, INFINITE);
    CloseHandle(serverProcess.hProcess);
    return 1;
  }

  if (!writeAll(hRequestWrite, (const BYTE *)fileName, (DWORD)strlen(fileName))
      || !writeAll(hRequestWrite, (const BYTE *)"\n", 1))
  {
    printf("Client: WriteFile failed: %lu\n", GetLastError());
    CloseHandle(hRequestWrite);
    CloseHandle(hResponseRead);
    WaitForSingleObject(serverProcess.hProcess, INFINITE);
    CloseHandle(serverProcess.hProcess);
    return 1;
  }

  CloseHandle(hRequestWrite);

  printf("\n[Client] Server response:\n");

  HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);
  BYTE buffer[256];
  DWORD bytesRead;

  while (TRUE)
  {
    if (!ReadFile(hResponseRead, buffer, sizeof(buffer), &bytesRead, NULL))
    {
      if (GetLastError() == ERROR_BROKEN_PIPE)
      {
        break;
      }

      printf("\nClient: ReadFile failed: %lu\n", GetLastError());
      break;
    }

    if (bytesRead == 0)
    {
      break;
    }

    if (!writeAll(hOutput, buffer, bytesRead))
    {
      printf("\nClient: WriteFile failed: %lu\n", GetLastError());
      break;
    }
  }

  CloseHandle(hResponseRead);
  WaitForSingleObject(serverProcess.hProcess, INFINITE);
  DWORD exitCode;
  GetExitCodeProcess(serverProcess.hProcess, &exitCode);
  printf("\n[Client] Server exit code: %lu\n", exitCode);
  CloseHandle(serverProcess.hProcess);

  return 0;
}
