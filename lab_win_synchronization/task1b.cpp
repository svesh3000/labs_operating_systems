#include <cstdio>
#include <windows.h>

const int N = 5;

struct Data
{
  int id;
  double value;
  char name[20];
};

Data buf[N];
int in = 0;
int out = 0;

HANDLE semEmpty;
HANDLE semFull;
HANDLE mutexBuf;

DWORD WINAPI Producer(LPVOID lpParameter)
{
  int nitems = *(int *)lpParameter;
  for (int i = 0; i < nitems; i++)
  {
    WaitForSingleObject(semEmpty, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    in = i % N;
    buf[in].id = i;
    buf[in].value = i;
    sprintf_s(buf[in].name, "Item_%d", i);

    printf("[Producer] PUT elem %d  to %d\n", i, in);

    ReleaseMutex(mutexBuf);
    ReleaseSemaphore(semFull, 1, NULL);
  }
  return 0;
}

DWORD WINAPI Consumer(LPVOID lpParameter)
{
  int nitems = *(int *)lpParameter;
  for (int i = 0; i < nitems; i++)
  {
    WaitForSingleObject(semFull, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    out = i % N;
    printf("[Consumer] READ: id=%d, value=%.1f, name=%s (from %d)\n", buf[out].id, buf[out].value, buf[out].name, out);

    ReleaseMutex(mutexBuf);
    ReleaseSemaphore(semEmpty, 1, NULL);
  }
  return 0;
}

int main()
{
  semEmpty = CreateSemaphore(NULL, N, N, NULL);
  semFull = CreateSemaphore(NULL, 0, N, NULL);
  mutexBuf = CreateMutex(NULL, FALSE, NULL);

  HANDLE hThreads[2];
  int nitems;
  printf("Input nitems: ");
  scanf("%d", &nitems);
  hThreads[0] = CreateThread(NULL, 0, Producer, &nitems, 0, NULL);
  hThreads[1] = CreateThread(NULL, 0, Consumer, &nitems, 0, NULL);

  WaitForMultipleObjects(2, hThreads, TRUE, INFINITE);

  CloseHandle(semEmpty);
  CloseHandle(semFull);
  CloseHandle(mutexBuf);
  CloseHandle(hThreads[0]);
  CloseHandle(hThreads[1]);

  printf("EXIT.\n");
  return 0;
}
