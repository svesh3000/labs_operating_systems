#include <stdio.h>
#include <string.h>
#include <windows.h>

int main()
{
  HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
  HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);

  char fileName[MAX_PATH];
  DWORD length = 0;
  BYTE ch;
  DWORD bytesRead, bytesWritten;
  while (TRUE)
  {
    if (!ReadFile(hInput, &ch, 1, &bytesRead, NULL))
    {
      fprintf(stderr, "Server: ReadFile failed: %lu\n", GetLastError());
      return 1;
    }

    if (bytesRead == 0 || ch == '\n')
    {
      break;
    }

    if (ch != '\r')
    {
      if (length >= sizeof(fileName) - 1)
      {
        const char * error = "Server: File name is too long\n";
        WriteFile(hOutput, error, (DWORD)strlen(error), &bytesWritten, NULL);
        return 1;
      }

      fileName[length++] = (char)ch;
    }
  }

  fileName[length] = '\0';

  HANDLE hFile = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hFile == INVALID_HANDLE_VALUE)
  {
    char error[256];
    DWORD errorCode = GetLastError();
    snprintf(error, sizeof(error), "Server: Cannot open file. Error code: %lu\n", errorCode);
    WriteFile(hOutput, error, (DWORD)strlen(error), &bytesWritten, NULL);
    return 1;
  }

  BYTE buffer[256];
  while (TRUE)
  {
    if (!ReadFile(hFile, buffer, sizeof(buffer), &bytesRead, NULL))
    {
      fprintf(stderr, "Server: File ReadFile failed: %lu\n", GetLastError());
      CloseHandle(hFile);
      return 1;
    }

    if (bytesRead == 0)
    {
      break;
    }

    DWORD totalWritten = 0;
    while (totalWritten < bytesRead)
    {
      if (!WriteFile(hOutput, buffer + totalWritten, bytesRead - totalWritten, &bytesWritten, NULL)
          || bytesWritten == 0)
      {
        fprintf(stderr, "Server: WriteFile failed: %lu\n", GetLastError());
        CloseHandle(hFile);
        return 1;
      }

      totalWritten += bytesWritten;
    }
  }

  CloseHandle(hFile);
  return 0;
}
