#include <stdio.h>
#include <string.h>
#include <windows.h>


char Name[50];
char path[200];
char str[200];

HANDLE hEvent;

SECURITY_ATTRIBUTES SecurityAttributes;

PROCESS_INFORMATION ProcessInf;

STARTUPINFO StartInfo;

int main(int argc, char * argv[])
{
  strcpy_s(Name, "Parent");

  SecurityAttributes.bInheritHandle = TRUE;
  SecurityAttributes.lpSecurityDescriptor = NULL;
  SecurityAttributes.nLength = sizeof(SecurityAttributes);

  // printf("Enter path to child process:\n");
  // gets(path);
  strcpy_s(path, "c:\\Users\\Admin\\source\\repos\\child\\debug");
  strcat_s(path, "\\");

  strcat_s(path, "child.exe");
  strcat_s(path, " ");

  hEvent = CreateEvent(&SecurityAttributes, FALSE, TRUE, NULL);

  _itoa_s((int)hEvent, str, 10);
  strcat_s(path, str);

  memset(&StartInfo, 0, sizeof(StartInfo));
  StartInfo.cb = sizeof(StartInfo);
  // StartInfo.lpTitle="Child";

  if (!CreateProcess(NULL, path, NULL, NULL, TRUE, CREATE_NEW_CONSOLE, NULL, NULL, &StartInfo, &ProcessInf))
  {
    printf("Could not create child process!\n");
    CloseHandle(hEvent);
    return 0;
  }

  while (TRUE)
  {
    strcpy_s(str, "a");

    WaitForSingleObject(hEvent, INFINITE);

    printf("Hello! My name is %s\n", Name);

    while (strcmp(str, "good buy"))
    {
      if (!strcmp(str, "exit"))
      {
        SetEvent(hEvent);

        CloseHandle(hEvent);

        return 0;
      }

      gets_s(str);
      printf("User input %s\n", str);
    }

    printf("good buy!\n");
    SetEvent(hEvent);
  }

  return 0;
}
