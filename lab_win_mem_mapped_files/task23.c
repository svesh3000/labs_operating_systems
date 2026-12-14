#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define BUFFER_SIZE sizeof(Slot)

#define MAP1_NAME "Local\\LabMap1"
#define MAP2_NAME "Local\\LabMap2"

#define EMPTY1_NAME "Local\\Empty1"
#define FULL1_NAME "Local\\Full1"
#define EMPTY2_NAME "Local\\Empty2"
#define FULL2_NAME "Local\\Full2"

#define PIPE_NAME "\\\\.\\pipe\\LabPipe"

#define EOF_CODE 256

typedef struct
{
  BYTE data;
  LONG eof;
} Slot;

typedef struct
{
  HANDLE mapping;
  HANDLE empty;
  HANDLE full;
  Slot * slot;
} Shared;

int openShared(Shared * s, const char * mapName, const char * emptyName, const char * fullName)
{
  s->mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, mapName);
  if (s->mapping == NULL)
  {
    return 0;
  }

  s->slot = (Slot *)MapViewOfFile(s->mapping, FILE_MAP_ALL_ACCESS, 0, 0, BUFFER_SIZE);

  if (s->slot == NULL)
  {
    return 0;
  }

  s->empty = OpenEventA(EVENT_MODIFY_STATE | SYNCHRONIZE, FALSE, emptyName);
  s->full = OpenEventA(EVENT_MODIFY_STATE | SYNCHRONIZE, FALSE, fullName);

  return s->empty != NULL && s->full != NULL;
}

void closeShared(Shared * s)
{
  if (s->slot != NULL)
  {
    UnmapViewOfFile(s->slot);
  }

  if (s->mapping != NULL)
  {
    CloseHandle(s->mapping);
  }

  if (s->empty != NULL)
  {
    CloseHandle(s->empty);
  }

  if (s->full != NULL)
  {
    CloseHandle(s->full);
  }
}

BYTE encryptByte(BYTE c)
{
  if (c >= 'a' && c <= 'z')
  {
    return (BYTE)(c - 'a' + 'A');
  }

  if (c >= 'A' && c <= 'Z')
  {
    return (BYTE)(c - 'A' + 'a');
  }

  return c;
}

int sendWord(HANDLE pipe, WORD value)
{
  DWORD written;

  return WriteFile(pipe, &value, sizeof(value), &written, NULL) && written == sizeof(value);
}

int receiveWord(HANDLE pipe, WORD * value)
{
  DWORD received = 0;
  BYTE * ptr = (BYTE *)value;

  while (received < sizeof(*value))
  {
    DWORD n;

    if (!ReadFile(pipe, ptr + received, sizeof(*value) - received, &n, NULL) || n == 0)
    {
      return 0;
    }

    received += n;
  }

  return 1;
}

int producer(const char * fileName)
{
  Shared shared = {0};
  HANDLE file;
  BYTE c;
  DWORD readBytes;

  srand((unsigned int)GetTickCount());

  file = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

  if (file == INVALID_HANDLE_VALUE)
  {
    printf("Producer: cannot open source file\n");
    return 1;
  }

  if (!openShared(&shared, MAP1_NAME, EMPTY1_NAME, FULL1_NAME))
  {
    printf("Producer: cannot open shared memory\n");
    CloseHandle(file);
    closeShared(&shared);
    return 1;
  }

  printf("Producer started\n");

  while (1)
  {
    if (!ReadFile(file, &c, 1, &readBytes, NULL))
    {
      break;
    }

    Sleep(rand() % 100);

    WaitForSingleObject(shared.empty, INFINITE);

    if (readBytes == 0)
    {
      shared.slot->eof = 1;
      SetEvent(shared.full);
      break;
    }

    shared.slot->data = c;
    shared.slot->eof = 0;

    SetEvent(shared.full);
  }

  if (readBytes == 0)
  {
    printf("Producer: finished\n");
  }

  CloseHandle(file);
  closeShared(&shared);

  return 0;
}

int encryptor()
{
  Shared shared = {0};
  HANDLE pipe;
  WORD value;

  srand((unsigned int)GetTickCount());

  if (!openShared(&shared, MAP1_NAME, EMPTY1_NAME, FULL1_NAME))
  {
    printf("Encryptor: cannot open shared memory\n");
    return 1;
  }

  pipe = CreateNamedPipeA(
      PIPE_NAME, PIPE_ACCESS_OUTBOUND, PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT, 1, 0, 0, 0, NULL);

  if (pipe == INVALID_HANDLE_VALUE)
  {
    printf("Encryptor: CreateNamedPipe failed: %lu\n", (unsigned long)GetLastError());
    closeShared(&shared);
    return 1;
  }

  printf("Encryptor: waiting for decryptor\n");

  if (!ConnectNamedPipe(pipe, NULL) && GetLastError() != ERROR_PIPE_CONNECTED)
  {
    printf("Encryptor: connection failed\n");
    CloseHandle(pipe);
    closeShared(&shared);
    return 1;
  }

  printf("Encryptor started\n");

  while (1)
  {
    WaitForSingleObject(shared.full, INFINITE);

    if (shared.slot->eof)
    {
      SetEvent(shared.empty);
      sendWord(pipe, EOF_CODE);
      break;
    }

    value = encryptByte(shared.slot->data);

    SetEvent(shared.empty);

    Sleep(rand() % 150);

    if (!sendWord(pipe, value))
    {
      break;
    }
  }

  printf("Encryptor: finished\n");

  FlushFileBuffers(pipe);
  DisconnectNamedPipe(pipe);
  CloseHandle(pipe);
  closeShared(&shared);

  return 0;
}

int decryptor(void)
{
  Shared shared = {0};
  HANDLE pipe;
  WORD value;

  srand((unsigned int)GetTickCount());

  if (!openShared(&shared, MAP2_NAME, EMPTY2_NAME, FULL2_NAME))
  {
    printf("Decryptor: cannot open shared memory\n");
    return 1;
  }

  printf("Decryptor: connecting to pipe\n");

  while (1)
  {
    pipe = CreateFileA(PIPE_NAME, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (pipe != INVALID_HANDLE_VALUE)
    {
      break;
    }

    if (GetLastError() != ERROR_PIPE_BUSY)
    {
      printf("Decryptor: cannot connect to pipe\n");
      closeShared(&shared);
      return 1;
    }

    WaitNamedPipeA(PIPE_NAME, 1000);
  }

  printf("Decryptor started\n");

  while (receiveWord(pipe, &value))
  {
    WaitForSingleObject(shared.empty, INFINITE);

    if (value == EOF_CODE)
    {
      shared.slot->eof = 1;
      SetEvent(shared.full);
      break;
    }

    Sleep(rand() % 120);

    shared.slot->data = encryptByte((BYTE)value);
    shared.slot->eof = 0;

    SetEvent(shared.full);
  }

  printf("Decryptor: finished\n");

  CloseHandle(pipe);
  closeShared(&shared);

  return 0;
}

int consumer(const char * fileName)
{
  Shared shared = {0};
  HANDLE file;
  DWORD written;

  srand((unsigned int)GetTickCount());

  file = CreateFileA(fileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

  if (file == INVALID_HANDLE_VALUE)
  {
    printf("Consumer: cannot create output file\n");
    return 1;
  }

  if (!openShared(&shared, MAP2_NAME, EMPTY2_NAME, FULL2_NAME))
  {
    printf("Consumer: cannot open shared memory\n");
    CloseHandle(file);
    closeShared(&shared);
    return 1;
  }

  printf("Consumer started\n");

  while (1)
  {
    WaitForSingleObject(shared.full, INFINITE);

    if (shared.slot->eof)
    {
      SetEvent(shared.empty);
      break;
    }

    Sleep(rand() % 200);

    if (!WriteFile(file, &shared.slot->data, 1, &written, NULL) || written != 1)
    {
      printf("Consumer: write failed\n");
      break;
    }

    SetEvent(shared.empty);
  }

  printf("Consumer: finished\n");

  CloseHandle(file);
  closeShared(&shared);

  return 0;
}

HANDLE createMapping(const char * fileName, const char * mapName)
{
  HANDLE file;
  HANDLE mapping;

  LARGE_INTEGER size;
  size.QuadPart = sizeof(Slot);

  file = CreateFileA(fileName, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS,
      FILE_ATTRIBUTE_NORMAL, NULL);

  if (file == INVALID_HANDLE_VALUE)
  {
    return NULL;
  }

  if (!SetFilePointerEx(file, size, NULL, FILE_BEGIN) || !SetEndOfFile(file))
  {
    CloseHandle(file);
    return NULL;
  }

  mapping = CreateFileMappingA(file, NULL, PAGE_READWRITE, 0, sizeof(Slot), mapName);

  CloseHandle(file);
  return mapping;
}

HANDLE startProcess(const char * exe, const char * role, const char * fileName, PROCESS_INFORMATION * pi)
{
  STARTUPINFOA si = {0};
  char command[1024];

  si.cb = sizeof(si);

  if (fileName != NULL)
  {
    snprintf(command, sizeof(command), "\"%s\" %s \"%s\"", exe, role, fileName);
  }
  else
  {
    snprintf(command, sizeof(command), "\"%s\" %s", exe, role);
  }

  if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, pi))
  {
    printf("CreateProcess failed: %lu\n", (unsigned long)GetLastError());
    return NULL;
  }

  return pi->hProcess;
}

int main(int argc, char * argv[])
{
  HANDLE map1, map2;
  HANDLE empty1, full1, empty2, full2;

  HANDLE files[4];
  PROCESS_INFORMATION pi[4] = {0};

  char exe[MAX_PATH];

  if (argc > 1)
  {
    if (strcmp(argv[1], "producer") == 0)
    {
      return producer(argv[2]);
    }

    if (strcmp(argv[1], "encryptor") == 0)
    {
      return encryptor();
    }

    if (strcmp(argv[1], "decryptor") == 0)
    {
      return decryptor();
    }

    if (strcmp(argv[1], "consumer") == 0)
    {
      return consumer(argv[2]);
    }
  }

  if (argc < 3)
  {
    printf("Usage: task23.exe input.txt output.txt\n");
    return 1;
  }

  GetModuleFileNameA(NULL, exe, MAX_PATH);

  map1 = createMapping("stage1.bin", MAP1_NAME);
  map2 = createMapping("stage2.bin", MAP2_NAME);

  if (map1 == NULL || map2 == NULL)
  {
    printf("Cannot create memory mappings\n");
    return 1;
  }

  empty1 = CreateEventA(NULL, FALSE, TRUE, EMPTY1_NAME);
  full1 = CreateEventA(NULL, FALSE, FALSE, FULL1_NAME);
  empty2 = CreateEventA(NULL, FALSE, TRUE, EMPTY2_NAME);
  full2 = CreateEventA(NULL, FALSE, FALSE, FULL2_NAME);

  if (!empty1 || !full1 || !empty2 || !full2)
  {
    printf("Cannot create synchronization events\n");
    return 1;
  }

  printf("Starting processes...\n");

  files[0] = startProcess(exe, "producer", argv[1], &pi[0]);
  Sleep(200);

  files[1] = startProcess(exe, "encryptor", NULL, &pi[1]);
  Sleep(200);

  files[2] = startProcess(exe, "decryptor", NULL, &pi[2]);
  Sleep(200);

  files[3] = startProcess(exe, "consumer", argv[2], &pi[3]);

  for (int i = 0; i < 4; i++)
  {
    if (files[i] == NULL)
    {
      break;
    }
  }

  for (int i = 0; i < 4; i++)
  {
    if (pi[i].hProcess != NULL)
    {
      WaitForSingleObject(pi[i].hProcess, INFINITE);
      CloseHandle(pi[i].hProcess);
      CloseHandle(pi[i].hThread);
    }
  }

  CloseHandle(map1);
  CloseHandle(map2);

  CloseHandle(empty1);
  CloseHandle(full1);
  CloseHandle(empty2);
  CloseHandle(full2);

  printf("All processes finished\n");
  printf("Result saved to %s\n", argv[2]);

  return 0;
}
