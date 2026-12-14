#include <stdio.h>
#include <windows.h>

int main(int argc, char * argv[])
{
  HANDLE hfile;
  HANDLE hfilemap;
  LARGE_INTEGER fileSize;

  PVOID pvfile;
  PSTR pchANSI;

  if (argc < 2)
  {
    printf("Usage: task1.exe input.txt\n");
    return 1;
  }

  hfile = CreateFileA(
      argv[1], GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  if (hfile == INVALID_HANDLE_VALUE)
  {
    printf("Cannot open file! %lu\n", GetLastError());
    return 1;
  }

  hfilemap = CreateFileMappingA(hfile, NULL, PAGE_READWRITE, 0, 0, NULL);
  if (hfilemap == NULL)
  {
    printf("Cannot create file mapping! %lu\n", GetLastError());
    CloseHandle(hfile);
    return 1;
  }

  if (!GetFileSizeEx(hfile, &fileSize))
  {
    printf("Cannot get file size! %lu\n", GetLastError());
    CloseHandle(hfilemap);
    CloseHandle(hfile);
    return 1;
  }

  if (fileSize.QuadPart == 0)
  {
    printf("File is empty\n");
    CloseHandle(hfilemap);
    CloseHandle(hfile);
    return 1;
  }

  pvfile = MapViewOfFile(hfilemap, FILE_MAP_ALL_ACCESS, 0, 0, (SIZE_T)fileSize.QuadPart);
  if (pvfile == NULL)
  {
    printf("Cannot map file! %lu\n", GetLastError());
    CloseHandle(hfilemap);
    CloseHandle(hfile);
    return 1;
  }

  pchANSI = (PSTR)pvfile;

  for (SIZE_T i = 0; i < (SIZE_T)fileSize.QuadPart; i++)
  {
    printf("ch = %c\n", pchANSI[i]);
    pchANSI[i] = 'A';
  }

  if (!FlushViewOfFile(pvfile, 0))
  {
    printf("FlushViewOfFile failed: %lu\n", GetLastError());
  }

  UnmapViewOfFile(pvfile);

  CloseHandle(hfilemap);
  CloseHandle(hfile);

  printf("\nFile modified successfully!\n");

  return 0;
}
