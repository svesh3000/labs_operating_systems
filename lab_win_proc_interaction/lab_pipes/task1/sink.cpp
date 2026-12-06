#include <stdio.h>
#include <windows.h>

int main()
{
  HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
  HANDLE hOutput = CreateFileA("output.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hOutput == INVALID_HANDLE_VALUE)
  {
    printf("Sink: can't create output.txt: %lu\n", GetLastError());
    return 1;
  }

  BYTE buffer[256];
  DWORD bytesRead, bytesWritten;

  while (TRUE)
  {
    if (!ReadFile(hInput, buffer, sizeof(buffer), &bytesRead, NULL))
    {
      if (GetLastError() == ERROR_BROKEN_PIPE)
      {
        break;
      }

      printf("Sink: ReadFile failed: %lu\n", GetLastError());
      CloseHandle(hOutput);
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
        printf("Sink: WriteFile failed: %lu\n", GetLastError());
        CloseHandle(hOutput);
        return 1;
      }

      totalWritten += bytesWritten;
    }

    printf("[Sink] Received %lu bytes\n", bytesRead);

    Sleep(100);
  }

  CloseHandle(hOutput);

  printf("[Sink] Finished\n");

  return 0;
}
