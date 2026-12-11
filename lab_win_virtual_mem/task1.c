#include <stdio.h>
#include <windows.h>

#define PAGELIMIT 10

BYTE * lpNxtPage;
DWORD dwPages = 0;
DWORD dwPageSize;

INT PageFaultExceptionFilter(DWORD dwCode)
{
  if (dwCode != EXCEPTION_ACCESS_VIOLATION)
  {
    printf("This is not a page fault\n");
    return EXCEPTION_EXECUTE_HANDLER;
  }

  printf("Page fault\n");

  if (dwPages >= PAGELIMIT)
  {
    printf("Page limit reached\n");
    return EXCEPTION_EXECUTE_HANDLER;
  }

  LPVOID lpvResult = VirtualAlloc((LPVOID)lpNxtPage, dwPageSize, MEM_COMMIT, PAGE_READWRITE);
  if (lpvResult == NULL)
  {
    DWORD error = GetLastError();
    printf("VirtualAlloc failed: %lu\n", (unsigned long)error);

    return EXCEPTION_EXECUTE_HANDLER;
  }

  printf("Next page committed\n");
  dwPages++;
  lpNxtPage += dwPageSize;

  return EXCEPTION_CONTINUE_EXECUTION;
}

int main(void)
{
  LPVOID lpvBase;
  BYTE * lpPtr;

  SIZE_T i;
  SIZE_T regionSize;

  BOOL bSuccess;
  SYSTEM_INFO sysInfo;

  GetSystemInfo(&sysInfo);
  printf("Page size: %lu\n", (unsigned long)sysInfo.dwPageSize);
  printf("Processor type: %lu\n", (unsigned long)sysInfo.dwProcessorType);
  printf("Number of processors: %lu\n", (unsigned long)sysInfo.dwNumberOfProcessors);

  dwPageSize = sysInfo.dwPageSize;
  regionSize = (SIZE_T)PAGELIMIT * dwPageSize;

  lpvBase = VirtualAlloc(NULL, regionSize, MEM_RESERVE, PAGE_NOACCESS);
  if (lpvBase == NULL)
  {
    printf("Failed to reserve memory\n");
    return 1;
  }
  printf("Memory reserved\n");

  lpPtr = (BYTE *)lpvBase;
  lpNxtPage = lpPtr;
  for (i = 0; i < regionSize; i++)
  {
    __try
    {
      lpPtr[i] = 'A';
      if (i % dwPageSize == 0)
      {
        printf("Wrote A to page %lu\n", (unsigned long)(i / dwPageSize + 1));
      }
    }

    __except (PageFaultExceptionFilter(GetExceptionCode()))
    {
      printf("Failed to handle exception\n");
      VirtualFree(lpvBase, 0, MEM_RELEASE);
      return 1;
    }
  }

  printf("\nWriting completed\n");
  printf("Total committed pages: %lu\n", (unsigned long)dwPages);

  bSuccess = VirtualFree(lpvBase, 0, MEM_RELEASE);
  if (!bSuccess)
  {
    printf("Failed to release memory: %lu\n", (unsigned long)GetLastError());
    return 1;
  }
  printf("Memory released successfully\n");

  return 0;
}
