#include <stdio.h>
#include <windows.h>

int main()
{
  HANDLE hInput
      = CreateFileA("input.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

  if (hInput == INVALID_HANDLE_VALUE)
  {
    fprintf(stderr, "Source: can't open input.txt: %lu\n", GetLastError());
    return 1;
  }

  HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);

  BYTE buffer[256];
  DWORD bytesRead, bytesWritten;

  while (TRUE)
  {
    if (!ReadFile(hInput, buffer, sizeof(buffer), &bytesRead, NULL))
    {
      fprintf(stderr, "Source: ReadFile failed: %lu\n", GetLastError());
      CloseHandle(hInput);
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
        fprintf(stderr, "Source: WriteFile failed: %lu\n", GetLastError());
        CloseHandle(hInput);
        return 1;
      }

      totalWritten += bytesWritten;
    }

    fprintf(stderr, "[Source] Sent %lu bytes\n", bytesRead);
    Sleep(10);
  }

  CloseHandle(hInput);
  fprintf(stderr, "[Source] Finished\n");
  return 0;
}
