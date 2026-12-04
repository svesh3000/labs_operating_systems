#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <aclapi.h>
#include <stdio.h>
#include <windows.h>

bool checkWin(BOOL success, const char * name)
{
  if (!success)
  {
    printf("%s failed: %lu\n", name, GetLastError());
  }

  return success != FALSE;
}

bool checkResult(DWORD result, const char * name)
{
  if (result != ERROR_SUCCESS)
  {
    printf("%s failed: %lu\n", name, result);
  }

  return result == ERROR_SUCCESS;
}

void printRights(PACL dacl, PSID sid, const char * label)
{
  TRUSTEE_A trustee = {};
  BuildTrusteeWithSidA(&trustee, sid);

  ACCESS_MASK rights = 0;
  DWORD result = GetEffectiveRightsFromAclA(dacl, &trustee, &rights);
  if (result == ERROR_SUCCESS)
  {
    printf("%s: 0x%08lX\n", label, rights);
  }
  else
  {
    printf("GetEffectiveRightsFromAcl failed: %lu\n", result);
  }
}

int main()
{
  char eventName[] = "Global\\AccessTestEvent";

  HANDLE hEvent = NULL;
  HANDLE hOldEvent = NULL;
  HANDLE hNewEvent = NULL;

  PSECURITY_DESCRIPTOR oldSD = NULL;
  PSECURITY_DESCRIPTOR updatedSD = NULL;

  PACL oldDACL = NULL;
  PACL newDACL = NULL;
  PACL updatedDACL = NULL;

  int exitCode = 1;

  do
  {
    hEvent = CreateEventA(NULL, FALSE, FALSE, eventName);
    if (!checkWin(hEvent != NULL, "CreateEvent"))
    {
      break;
    }
    printf("[Main] Event created\n");

    hOldEvent = OpenEventA(EVENT_MODIFY_STATE, FALSE, eventName);
    if (!checkWin(hOldEvent != NULL, "Initial OpenEvent"))
    {
      break;
    }
    printf("[Main] Event opened with EVENT_MODIFY_STATE\n");

    DWORD result = GetNamedSecurityInfoA(
        eventName, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, &oldDACL, NULL, &oldSD);
    if (!checkResult(result, "GetNamedSecurityInfo"))
    {
      break;
    }
    printf("[Main] Original DACL obtained\n");

    BYTE sidBuffer[SECURITY_MAX_SID_SIZE];
    DWORD sidSize = sizeof(sidBuffer);
    PSID everyoneSID = sidBuffer;
    if (!checkWin(CreateWellKnownSid(WinWorldSid, NULL, everyoneSID, &sidSize), "CreateWellKnownSid"))
    {
      break;
    }

    wchar_t accountName[256];
    wchar_t domainName[256];
    DWORD nameSize = 256;
    DWORD domainSize = 256;
    SID_NAME_USE sidType;
    if (!checkWin(LookupAccountSidW(NULL, everyoneSID, accountName, &nameSize, domainName, &domainSize, &sidType),
            "LookupAccountSid"))
    {
      break;
    }
    char accountUtf8[1024];
    WideCharToMultiByte(CP_UTF8, 0, accountName, -1, accountUtf8, sizeof(accountUtf8), NULL, NULL);
    SetConsoleOutputCP(CP_UTF8);
    printf("[Main] Account: %s\n", accountUtf8);
    printRights(oldDACL, everyoneSID, "[Main] Original rights");

    DWORD aceSize = sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD) + GetLengthSid(everyoneSID);
    DWORD aclSize = sizeof(ACL) + 2 * aceSize;
    newDACL = (PACL)LocalAlloc(LPTR, aclSize);
    if (!checkWin(newDACL != NULL, "LocalAlloc"))
    {
      break;
    }

    if (!checkWin(InitializeAcl(newDACL, aclSize, ACL_REVISION), "InitializeAcl"))
    {
      break;
    }
    if (!checkWin(AddAccessDeniedAce(newDACL, ACL_REVISION, EVENT_MODIFY_STATE, everyoneSID), "AddAccessDeniedAce"))
    {
      break;
    }
    if (!checkWin(AddAccessAllowedAce(newDACL, ACL_REVISION, SYNCHRONIZE, everyoneSID), "AddAccessAllowedAce"))
    {
      break;
    }
    printf("[Main] New DACL created\n");

    result = SetNamedSecurityInfoA(eventName, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, newDACL, NULL);
    if (!checkResult(result, "SetNamedSecurityInfo"))
    {
      break;
    }
    printf("[Main] DACL changed using SetNamedSecurityInfo\n");

    result = GetSecurityInfo(
        hEvent, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, &updatedDACL, NULL, &updatedSD);
    if (!checkResult(result, "GetSecurityInfo"))
    {
      break;
    }
    printf("[Main] Updated DACL obtained\n");
    printRights(updatedDACL, everyoneSID, "[Main] Updated rights");

    result = SetSecurityInfo(hEvent, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, newDACL, NULL);
    if (!checkResult(result, "SetSecurityInfo"))
    {
      break;
    }
    printf("[Main] DACL set using SetSecurityInfo\n");

    hNewEvent = OpenEventA(EVENT_MODIFY_STATE, FALSE, eventName);
    DWORD openError = hNewEvent ? ERROR_SUCCESS : GetLastError();
    if (hNewEvent || openError != ERROR_ACCESS_DENIED)
    {
      printf("[Main] Unexpected OpenEvent result: %lu\n", openError);
      break;
    }
    printf("[Main] New OpenEvent denied as expected\n");

    if (!checkWin(SetEvent(hOldEvent), "SetEvent"))
    {
      break;
    }
    printf("[Main] SetEvent using the old handle succeeded\n");

    exitCode = 0;
  }
  while (false);

  if (hNewEvent)
  {
    CloseHandle(hNewEvent);
  }
  if (hOldEvent)
  {
    CloseHandle(hOldEvent);
  }
  if (hEvent)
  {
    CloseHandle(hEvent);
  }
  if (updatedSD)
  {
    LocalFree(updatedSD);
  }
  if (oldSD)
  {
    LocalFree(oldSD);
  }
  if (newDACL)
  {
    LocalFree(newDACL);
  }
  printf("[Main] Program finished\n");

  return exitCode;
}
