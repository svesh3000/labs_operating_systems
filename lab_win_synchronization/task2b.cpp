#include <cstdio>
#include <windows.h>

const int N = 5;
const int THREADS = 5;

struct Data
{
  int id;
  double value;
  char name[20];
};

struct ThreadArgs
{
  int num;
  int nitems;
};

Data buf[N];
int in = 0;
int out = 0;
int item_counter = 0;

HANDLE semEmpty;
HANDLE semFull;
HANDLE mutexBuf;

DWORD WINAPI Producer(LPVOID lpParameter)
{
  ThreadArgs * args = (ThreadArgs *)lpParameter;

  int num = args->num;
  int nitems = args->nitems;

  for (int i = 0; i < nitems; i++)
  {
    WaitForSingleObject(semEmpty, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    item_counter++;

    buf[in].id = item_counter;
    buf[in].value = item_counter;
    sprintf_s(buf[in].name, sizeof(buf[in].name), "Item_%d", item_counter);

    printf("[Producer %d] Created item %d in cell %d\n", num, item_counter, in);

    in = (in + 1) % N;

    ReleaseMutex(mutexBuf);
    ReleaseSemaphore(semFull, 1, NULL);
  }

  return 0;
}

DWORD WINAPI Consumer(LPVOID lpParameter)
{
  ThreadArgs * args = (ThreadArgs *)lpParameter;

  int num = args->num;
  int nitems = args->nitems;

  for (int i = 0; i < nitems; i++)
  {
    WaitForSingleObject(semFull, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    printf("[Consumer %d] Read: id=%d, value=%.1f, name=%s (from cell %d)\n", num, buf[out].id, buf[out].value,
        buf[out].name, out);

    out = (out + 1) % N;

    ReleaseMutex(mutexBuf);
    ReleaseSemaphore(semEmpty, 1, NULL);
  }

  return 0;
}

int main()
{
  int nitems;

  printf("Input nitems: ");
  scanf("%d", &nitems);

  if (nitems <= 0)
  {
    printf("Invalid number of items\n");
    return 1;
  }

  semEmpty = CreateSemaphore(NULL, N, N, NULL);
  semFull = CreateSemaphore(NULL, 0, N, NULL);
  mutexBuf = CreateMutex(NULL, FALSE, NULL);

  if (!semEmpty || !semFull || !mutexBuf)
  {
    printf("Synchronization object creation failed\n");
    return 1;
  }

  printf("Starting %d producers and %d consumers...\n", THREADS, THREADS);

  HANDLE hThreads[THREADS * 2];
  ThreadArgs args[THREADS * 2];

  for (int i = 0; i < THREADS; i++)
  {
    args[i].num = i;
    args[i].nitems = nitems;

    hThreads[i] = CreateThread(NULL, 0, Producer, &args[i], 0, NULL);
  }

  for (int i = 0; i < THREADS; i++)
  {
    args[i + THREADS].num = i;
    args[i + THREADS].nitems = nitems;

    hThreads[i + THREADS] = CreateThread(NULL, 0, Consumer, &args[i + THREADS], 0, NULL);
  }

  WaitForMultipleObjects(THREADS * 2, hThreads, TRUE, INFINITE);

  for (int i = 0; i < THREADS * 2; i++)
  {
    CloseHandle(hThreads[i]);
  }

  CloseHandle(semEmpty);
  CloseHandle(semFull);
  CloseHandle(mutexBuf);

  printf("Program finished.\n");

  return 0;
}
