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
  int item_counter = 0;
  int num = *((int *)lpParameter);

  while (TRUE)
  {
    WaitForSingleObject(semEmpty, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    buf[in].id = item_counter;
    buf[in].value = item_counter * 1.5;
    sprintf_s(buf[in].name, "Item_%d", item_counter);

    printf("[Producer%d] Создал элемент %d в ячейке %d\n", num, item_counter, in);

    in = (in + 1) % N;
    item_counter++;

    ReleaseMutex(mutexBuf);
    ReleaseSemaphore(semFull, 1, NULL);
    Sleep(500);
  }
  return 0;
}

DWORD WINAPI Consumer(LPVOID lpParameter)
{
  int num = *((int *)lpParameter);
  while (TRUE)
  {
    WaitForSingleObject(semFull, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    printf("[Consumer %d] Прочитал: id=%d, value=%.1f, name=%s (из ячейки %d)\n", num, buf[out].id, buf[out].value,
        buf[out].name, out);

    out = (out + 1) % N;

    ReleaseMutex(mutexBuf);
    ReleaseSemaphore(semEmpty, 1, NULL);
    Sleep(1000);
  }
  return 0;
}

int main()
{
  semEmpty = CreateSemaphore(NULL, N, N, NULL);
  semFull = CreateSemaphore(NULL, 0, N, NULL);
  mutexBuf = CreateMutex(NULL, FALSE, NULL);

  printf("Запуск Производителя и Потребителя...\n");
  HANDLE hThreads[10];
  int thargs[5];
  for (size_t i = 0; i < 5; i++)
  {
    thargs[i] = i;
    hThreads[i] = CreateThread(NULL, 0, Producer, thargs + i, 0, NULL);
  }
  for (size_t i = 0; i < 5; i++)
  {
    hThreads[i + 5] = CreateThread(NULL, 0, Consumer, thargs + i, 0, NULL);
  }
  WaitForMultipleObjects(2, hThreads, TRUE, 15000);

  CloseHandle(semEmpty);
  CloseHandle(semFull);
  CloseHandle(mutexBuf);
  for (size_t i = 0; i < 10; i++)
  {
    CloseHandle(hThreads[i]);
  }

  printf("Программа завершена.\n");
  return 0;
}
