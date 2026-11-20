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

  while (TRUE)
  {
    WaitForSingleObject(semEmpty, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    buf[in].id = item_counter;
    buf[in].value = item_counter * 1.5;
    sprintf_s(buf[in].name, "Item_%d", item_counter);

    printf("[Producer] Создал элемент %d в ячейке %d\n", item_counter, in);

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
  while (TRUE)
  {
    WaitForSingleObject(semFull, INFINITE);
    WaitForSingleObject(mutexBuf, INFINITE);

    printf("[Consumer] Прочитал: id=%d, value=%.1f, name=%s (из ячейки %d)\n", buf[out].id, buf[out].value,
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
  HANDLE hThreads[2];
  hThreads[0] = CreateThread(NULL, 0, Producer, NULL, 0, NULL);
  hThreads[1] = CreateThread(NULL, 0, Consumer, NULL, 0, NULL);

  WaitForMultipleObjects(2, hThreads, TRUE, 15000);

  CloseHandle(semEmpty);
  CloseHandle(semFull);
  CloseHandle(mutexBuf);
  CloseHandle(hThreads[0]);
  CloseHandle(hThreads[1]);

  printf("Программа завершена.\n");
  return 0;
}
