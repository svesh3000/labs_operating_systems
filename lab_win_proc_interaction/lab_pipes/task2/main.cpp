#include <stdio.h>
#include <windows.h>

bool setInherit(HANDLE h, BOOL inherit)
{
  return SetHandleInformation(h, HANDLE_FLAG_INHERIT, inherit ? HANDLE_FLAG_INHERIT : 0);
}

bool startProcess(const char * path, HANDLE hInput, HANDLE hOutput, PROCESS_INFORMATION * process)
{
  char commandLine[MAX_PATH + 2];
  snprintf(commandLine, sizeof(commandLine), "\"%s\"", path);

  STARTUPINFOA info = {};
  info.cb = sizeof(info);
  info.dwFlags = STARTF_USESTDHANDLES;
  info.hStdInput = hInput;
  info.hStdOutput = hOutput;
  info.hStdError = GetStdHandle(STD_ERROR_HANDLE);

  if (!CreateProcessA(path, commandLine, NULL, NULL, TRUE, 0, NULL, NULL, &info, process))
  {
    return false;
  }

  CloseHandle(process->hThread);
  return true;
}

void closePipes(HANDLE pipes[])
{
  for (int i = 0; i < 4; i++)
  {
    if (pipes[i] != NULL && pipes[i] != INVALID_HANDLE_VALUE)
    {
      CloseHandle(pipes[i]);
    }
  }
}

void stopProcess(PROCESS_INFORMATION & process)
{
  if (process.hProcess != NULL)
  {
    TerminateProcess(process.hProcess, 1);
    WaitForSingleObject(process.hProcess, INFINITE);
    CloseHandle(process.hProcess);
  }
}

int main()
{
  SECURITY_ATTRIBUTES sa = {};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;

  HANDLE hReadPipe1, hWritePipe1;
  HANDLE hReadPipe2, hWritePipe2;

  if (!CreatePipe(&hReadPipe1, &hWritePipe1, &sa, 0))
  {
    printf("First CreatePipe failed: %lu\n", GetLastError());
    return 1;
  }

  if (!CreatePipe(&hReadPipe2, &hWritePipe2, &sa, 0))
  {
    printf("Second CreatePipe failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe1);
    CloseHandle(hWritePipe1);
    return 1;
  }

  HANDLE pipes[4] = {hReadPipe1, hWritePipe1, hReadPipe2, hWritePipe2};

  for (int i = 0; i < 4; i++)
  {
    if (!setInherit(pipes[i], FALSE))
    {
      printf("SetHandleInformation failed: %lu\n", GetLastError());
      closePipes(pipes);
      return 1;
    }
  }

  char sourcePath[MAX_PATH];
  char filterPath[MAX_PATH];
  char sinkPath[MAX_PATH];

  DWORD sourceLength = GetFullPathNameA("source.exe", MAX_PATH, sourcePath, NULL);
  DWORD filterLength = GetFullPathNameA("filter.exe", MAX_PATH, filterPath, NULL);
  DWORD sinkLength = GetFullPathNameA("sink.exe", MAX_PATH, sinkPath, NULL);

  if (sourceLength == 0 || sourceLength >= MAX_PATH || filterLength == 0 || filterLength >= MAX_PATH || sinkLength == 0
      || sinkLength >= MAX_PATH)
  {
    printf("GetFullPathName failed: %lu\n", GetLastError());
    closePipes(pipes);
    return 1;
  }

  PROCESS_INFORMATION sourceProcess = {};
  PROCESS_INFORMATION filterProcess = {};
  PROCESS_INFORMATION sinkProcess = {};

  if (!setInherit(hWritePipe1, TRUE)
      || !startProcess(sourcePath, GetStdHandle(STD_INPUT_HANDLE), hWritePipe1, &sourceProcess))
  {
    printf("Source CreateProcess failed: %lu\n", GetLastError());
    closePipes(pipes);
    return 1;
  }

  printf("[Main] Source process created\n");

  setInherit(hWritePipe1, FALSE);

  if (!setInherit(hReadPipe1, TRUE) || !setInherit(hWritePipe2, TRUE)
      || !startProcess(filterPath, hReadPipe1, hWritePipe2, &filterProcess))
  {
    printf("Filter CreateProcess failed: %lu\n", GetLastError());
    closePipes(pipes);
    stopProcess(sourceProcess);
    return 1;
  }

  printf("[Main] Filter process created\n");

  setInherit(hReadPipe1, FALSE);
  setInherit(hWritePipe2, FALSE);

  if (!setInherit(hReadPipe2, TRUE)
      || !startProcess(sinkPath, hReadPipe2, GetStdHandle(STD_OUTPUT_HANDLE), &sinkProcess))
  {
    printf("Sink CreateProcess failed: %lu\n", GetLastError());
    closePipes(pipes);
    stopProcess(sourceProcess);
    stopProcess(filterProcess);
    return 1;
  }

  printf("[Main] Sink process created\n");

  closePipes(pipes);

  HANDLE processes[3] = {sourceProcess.hProcess, filterProcess.hProcess, sinkProcess.hProcess};

  printf("[Main] Waiting for processes...\n");

  DWORD result = WaitForMultipleObjects(3, processes, TRUE, INFINITE);

  if (result == WAIT_FAILED)
  {
    printf("WaitForMultipleObjects failed: %lu\n", GetLastError());
  }

  DWORD sourceExitCode, filterExitCode, sinkExitCode;

  GetExitCodeProcess(sourceProcess.hProcess, &sourceExitCode);
  GetExitCodeProcess(filterProcess.hProcess, &filterExitCode);
  GetExitCodeProcess(sinkProcess.hProcess, &sinkExitCode);

  printf("[Main] Source exit code: %lu\n", sourceExitCode);
  printf("[Main] Filter exit code: %lu\n", filterExitCode);
  printf("[Main] Sink exit code: %lu\n", sinkExitCode);

  CloseHandle(sourceProcess.hProcess);
  CloseHandle(filterProcess.hProcess);
  CloseHandle(sinkProcess.hProcess);

  return result == WAIT_OBJECT_0 ? 0 : 1;
}
