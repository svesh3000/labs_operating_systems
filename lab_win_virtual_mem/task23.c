#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <string.h>
#include <windows.h>

#define MAX_REGIONS 10
#define REPORT_FILE "memory_report.txt"

typedef struct
{
  LPVOID address;
  SIZE_T size;
} Region;

Region regions[MAX_REGIONS];

SYSTEM_INFO sysInfo;
CRITICAL_SECTION cs;
HANDLE stopEvent;

DWORD getProtection(char * name)
{
  if (strcmp(name, "PAGE_READONLY") == 0)
  {
    return PAGE_READONLY;
  }
  if (strcmp(name, "PAGE_READWRITE") == 0)
  {
    return PAGE_READWRITE;
  }
  if (strcmp(name, "PAGE_EXECUTE") == 0)
  {
    return PAGE_EXECUTE;
  }
  if (strcmp(name, "PAGE_EXECUTE_READ") == 0)
  {
    return PAGE_EXECUTE_READ;
  }
  if (strcmp(name, "PAGE_EXECUTE_READWRITE") == 0)
  {
    return PAGE_EXECUTE_READWRITE;
  }

  return 0;
}

void simActivity(int period, LPVOID address, DWORD size)
{
#ifdef REALTIME
  Sleep(period);
#else
  (void)period;
  Sleep(100);
#endif

  if (address != NULL)
  {
    ZeroMemory(address, size);
  }
}

void executeOperation(int op, int id, SIZE_T size, DWORD protection)
{
  Region * r = &regions[id];
  LPVOID result;

  if (op == 1)
  {
    if (r->address != NULL || size == 0)
    {
      printf("Region already exists or invalid size\n");
      return;
    }

    r->address = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
    if (r->address == NULL)
    {
      printf("Reserve failed: %lu\n", GetLastError());
      return;
    }

    r->size = size;
    printf("Region %d reserved\n", id);
    return;
  }

  if (op == 4)
  {
    if (r->address == NULL)
    {
      printf("Region does not exist\n");
      return;
    }

    if (!VirtualFree(r->address, 0, MEM_RELEASE))
    {
      printf("Release failed: %lu\n", GetLastError());
      return;
    }

    r->address = NULL;
    r->size = 0;
    printf("Region released\n");
    return;
  }

  if (r->address == NULL || size == 0 || size > r->size)
  {
    printf("Invalid region or block size\n");
    return;
  }

  switch (op)
  {
  case 2:
    result = VirtualAlloc(r->address, size, MEM_COMMIT, protection);
    if (result != NULL)
    {
      printf("Block committed\n");
    }
    else
    {
      printf("Commit failed: %lu\n", GetLastError());
    }
    break;

  case 3:
    result = VirtualAlloc(r->address, size, MEM_RESET, protection);
    if (result != NULL)
    {
      printf("Block reset\n");
    }
    else
    {
      printf("Reset failed: %lu\n", GetLastError());
    }
    break;

  case 5:
    if (VirtualFree(r->address, size, MEM_DECOMMIT))
    {
      printf("Block decommitted\n");
    }
    else
    {
      printf("Decommit failed: %lu\n", GetLastError());
    }
    break;

  case 6:
    if (VirtualLock(r->address, size))
    {
      printf("Block locked\n");
    }
    else
    {
      printf("Lock failed: %lu\n", GetLastError());
    }
    break;

  case 7:
    if (VirtualUnlock(r->address, size))
    {
      printf("Block unlocked\n");
    }
    else
    {
      printf("Unlock failed: %lu\n", GetLastError());
    }
    break;

  default:
    printf("Unknown operation\n");
  }
}

void writeReport(FILE * reportFID)
{
  MEMORYSTATUSEX mem;
  MEMORY_BASIC_INFORMATION mbi;

  ZeroMemory(&mem, sizeof(mem));
  mem.dwLength = sizeof(mem);

  GlobalMemoryStatusEx(&mem);

  EnterCriticalSection(&cs);

  fprintf(reportFID, "\n========== MEMORY REPORT ==========\n");

  fprintf(reportFID, "Page size: %lu bytes\n", sysInfo.dwPageSize);
  fprintf(reportFID, "Allocation granularity: %lu bytes\n", sysInfo.dwAllocationGranularity);

  fprintf(reportFID, "\nPhysical Memory:\n");
  fprintf(reportFID, "Total: %llu MB\n", mem.ullTotalPhys / (1024 * 1024));
  fprintf(reportFID, "Available: %llu MB\n", mem.ullAvailPhys / (1024 * 1024));

  fprintf(reportFID, "\nVirtual Memory:\n");
  fprintf(reportFID, "Total: %llu MB\n", mem.ullTotalVirtual / (1024 * 1024));
  fprintf(reportFID, "Available: %llu MB\n", mem.ullAvailVirtual / (1024 * 1024));

  fprintf(reportFID, "\nPage File:\n");
  fprintf(reportFID, "Total: %llu MB\n", mem.ullTotalPageFile / (1024 * 1024));
  fprintf(reportFID, "Available: %llu MB\n", mem.ullAvailPageFile / (1024 * 1024));

  fprintf(reportFID, "\nReserved regions:\n");

  for (int i = 0; i < MAX_REGIONS; i++)
  {
    if (regions[i].address != NULL && VirtualQuery(regions[i].address, &mbi, sizeof(mbi)))
    {
      fprintf(reportFID, "Region %d: address=%p, size=%llu, state=0x%lX, protect=0x%lX\n", i, regions[i].address,
          (unsigned long long)mbi.RegionSize, mbi.State, mbi.Protect);
    }
  }

  fprintf(reportFID, "===================================\n");
  fflush(reportFID);

  LeaveCriticalSection(&cs);
}

DWORD WINAPI monitorThread(LPVOID param)
{
  FILE * reportFID = (FILE *)param;
  while (WaitForSingleObject(stopEvent, 500) == WAIT_TIMEOUT)
  {
    writeReport(reportFID);
  }
  writeReport(reportFID);
  return 0;
}

int main(int argc, char * argv[])
{
  DWORD theClock = 0;
  DWORD time;

  int regionID, vmOp;
  unsigned long long sizeValue;
  SIZE_T size;

  char protectionName[32];
  DWORD protection;

  FILE * scriptFID;
  FILE * reportFID;

  HANDLE monitor;

  GetSystemInfo(&sysInfo);
  ZeroMemory(regions, sizeof(regions));
  InitializeCriticalSection(&cs);

  printf("Page size: %lu\n", sysInfo.dwPageSize);
  printf("Allocation granularity: %lu\n", sysInfo.dwAllocationGranularity);

  if (argc < 2)
  {
    printf("Usage: task23.exe script.txt\n");
    DeleteCriticalSection(&cs);
    return 1;
  }

  scriptFID = fopen(argv[1], "r");
  reportFID = fopen(REPORT_FILE, "w");

  if (scriptFID == NULL || reportFID == NULL)
  {
    printf("Cannot open files\n");
    if (scriptFID != NULL)
    {
      fclose(scriptFID);
    }
    if (reportFID != NULL)
    {
      fclose(reportFID);
    }
    DeleteCriticalSection(&cs);
    return 1;
  }

  stopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
  if (stopEvent == NULL)
  {
    printf("CreateEvent failed\n");
    fclose(scriptFID);
    fclose(reportFID);
    DeleteCriticalSection(&cs);
    return 1;
  }

  monitor = CreateThread(NULL, 0, monitorThread, reportFID, 0, NULL);
  if (monitor == NULL)
  {
    printf("CreateThread failed\n");
    CloseHandle(stopEvent);
    fclose(scriptFID);
    fclose(reportFID);
    DeleteCriticalSection(&cs);
    return 1;
  }

  while (fscanf(scriptFID, "%lu %d %d %llu %31s", &time, &regionID, &vmOp, &sizeValue, protectionName) == 5)
  {
    size = (SIZE_T)sizeValue;

    if (time < theClock)
    {
      printf("Invalid time\n");
      continue;
    }

    if (time > theClock)
    {
      simActivity((int)(time - theClock), NULL, 0);
    }

    theClock = time;

    if (regionID < 0 || regionID >= MAX_REGIONS)
    {
      printf("Invalid region ID\n");
      continue;
    }

    protection = getProtection(protectionName);
    if (protection == 0)
    {
      printf("Invalid protection\n");
      continue;
    }

    EnterCriticalSection(&cs);
    executeOperation(vmOp, regionID, size, protection);
    LeaveCriticalSection(&cs);
  }

  SetEvent(stopEvent);
  WaitForSingleObject(monitor, INFINITE);

  CloseHandle(monitor);
  CloseHandle(stopEvent);

  for (int i = 0; i < MAX_REGIONS; i++)
  {
    if (regions[i].address != NULL)
    {
      VirtualFree(regions[i].address, 0, MEM_RELEASE);
    }
  }

  fclose(scriptFID);
  fclose(reportFID);

  DeleteCriticalSection(&cs);

  printf("Simulation completed\n");
  printf("Report saved to %s\n", REPORT_FILE);

  return 0;
}
