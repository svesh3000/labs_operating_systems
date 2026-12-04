#include <stdio.h>
#include <windows.h>

int main(int argc, char * argv[])
{
  if (argc != 2)
  {
    printf("Client: invalid arguments\n");
    return 1;
  }

  printf("Client %s beginning to run\n", argv[1]);
  printf("Enter 'y' to finish this client:\n");

  while (TRUE)
  {
    int ch = getchar();

    if (ch == 'y')
    {
      break;
    }

    while (ch != '\n')
    {
      ch = getchar();
    }
  }

  printf("Client %s finished\n", argv[1]);

  return 0;
}
