#include <stdio.h>
#include <windows.h>

int main()
{
  SECURITY_ATTRIBUTES sa = {};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;
  HANDLE hReadPipe, hWritePipe;
  if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0))
  {
    printf("CreatePipe failed: %lu\n", GetLastError());
    return 1;
  }

  if (!SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0))
  {
    printf("SetHandleInformation failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    return 1;
  }

  char sourcePath[MAX_PATH];
  char sinkPath[MAX_PATH];
  DWORD sourceLength = GetFullPathNameA("source.exe", MAX_PATH, sourcePath, NULL);
  DWORD sinkLength = GetFullPathNameA("sink.exe", MAX_PATH, sinkPath, NULL);
  if (sourceLength == 0 || sourceLength >= MAX_PATH || sinkLength == 0 || sinkLength >= MAX_PATH)
  {
    printf("GetFullPathName failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    return 1;
  }

  char sourceCommand[MAX_PATH + 2];
  char sinkCommand[MAX_PATH + 2];
  snprintf(sourceCommand, sizeof(sourceCommand), "\"%s\"", sourcePath);
  snprintf(sinkCommand, sizeof(sinkCommand), "\"%s\"", sinkPath);

  STARTUPINFOA sourceInfo = {};
  sourceInfo.cb = sizeof(sourceInfo);
  sourceInfo.dwFlags = STARTF_USESTDHANDLES;
  sourceInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  sourceInfo.hStdOutput = hWritePipe;
  sourceInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  PROCESS_INFORMATION sourceProcess = {};
  if (!CreateProcessA(sourcePath, sourceCommand, NULL, NULL, TRUE, 0, NULL, NULL, &sourceInfo, &sourceProcess))
  {
    printf("Source CreateProcess failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    return 1;
  }
  printf("[Main] Source process created\n");
  CloseHandle(sourceProcess.hThread);
  CloseHandle(hWritePipe);

  if (!SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT))
  {
    printf("SetHandleInformation failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    TerminateProcess(sourceProcess.hProcess, 1);
    WaitForSingleObject(sourceProcess.hProcess, INFINITE);
    CloseHandle(sourceProcess.hProcess);
    return 1;
  }

  STARTUPINFOA sinkInfo = {};
  sinkInfo.cb = sizeof(sinkInfo);
  sinkInfo.dwFlags = STARTF_USESTDHANDLES;
  sinkInfo.hStdInput = hReadPipe;
  sinkInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
  sinkInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  PROCESS_INFORMATION sinkProcess = {};
  if (!CreateProcessA(sinkPath, sinkCommand, NULL, NULL, TRUE, 0, NULL, NULL, &sinkInfo, &sinkProcess))
  {
    printf("Sink CreateProcess failed: %lu\n", GetLastError());
    CloseHandle(hReadPipe);
    TerminateProcess(sourceProcess.hProcess, 1);
    WaitForSingleObject(sourceProcess.hProcess, INFINITE);
    CloseHandle(sourceProcess.hProcess);
    return 1;
  }
  printf("[Main] Sink process created\n");
  CloseHandle(sinkProcess.hThread);
  CloseHandle(hReadPipe);

  HANDLE processes[2] = {sourceProcess.hProcess, sinkProcess.hProcess};
  printf("[Main] Waiting for processes...\n");
  DWORD result = WaitForMultipleObjects(2, processes, TRUE, INFINITE);
  if (result == WAIT_FAILED)
  {
    printf("WaitForMultipleObjects failed: %lu\n", GetLastError());
  }

  DWORD sourceExitCode, sinkExitCode;
  GetExitCodeProcess(sourceProcess.hProcess, &sourceExitCode);
  GetExitCodeProcess(sinkProcess.hProcess, &sinkExitCode);

  printf("[Main] Source exit code: %lu\n", sourceExitCode);
  printf("[Main] Sink exit code: %lu\n", sinkExitCode);

  CloseHandle(sourceProcess.hProcess);
  CloseHandle(sinkProcess.hProcess);

  return result == WAIT_OBJECT_0 ? 0 : 1;
}
