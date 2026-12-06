#include <ctype.h>
#include <stdio.h>
#include <windows.h>

int main()
{
  HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
  HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);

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

      fprintf(stderr, "Filter: ReadFile failed: %lu\n", GetLastError());
      return 1;
    }

    if (bytesRead == 0)
    {
      break;
    }

    for (DWORD i = 0; i < bytesRead; i++)
    {
      buffer[i] = (BYTE)toupper((unsigned char)buffer[i]);
    }

    DWORD totalWritten = 0;

    while (totalWritten < bytesRead)
    {
      if (!WriteFile(hOutput, buffer + totalWritten, bytesRead - totalWritten, &bytesWritten, NULL)
          || bytesWritten == 0)
      {
        fprintf(stderr, "Filter: WriteFile failed: %lu\n", GetLastError());
        return 1;
      }

      totalWritten += bytesWritten;
    }

    fprintf(stderr, "[Filter] Processed %lu bytes\n", bytesRead);
    Sleep(50);
  }

  fprintf(stderr, "[Filter] Finished\n");
  return 0;
}
