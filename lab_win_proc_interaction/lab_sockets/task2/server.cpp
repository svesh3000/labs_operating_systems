#include <stdio.h>
#include <string.h>
#include <windows.h>

DWORD WINAPI ClientThread(LPVOID lpParam)
{
  SOCKET clientSock = (SOCKET)(UINT_PTR)lpParam;
  printf("Client connected. Thread ID: %lu\n", GetCurrentThreadId());

  const char * message = "Hello from server!";
  if (send(clientSock, message, (int)strlen(message), 0) == SOCKET_ERROR)
  {
    printf("Send failed: %d\n", WSAGetLastError());
  }
  else
  {
    printf("Message sent: %s\n", message);
  }

  char buffer[256] = {};
  int bytesReceived = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
  if (bytesReceived > 0)
  {
    buffer[bytesReceived] = '\0';
    printf("Client response: %s\n", buffer);
  }
  else if (bytesReceived == 0)
  {
    printf("Client disconnected.\n");
  }
  else
  {
    printf("Receive failed: %d\n", WSAGetLastError());
  }

  closesocket(clientSock);
  printf("Client connection closed.\n");

  return 0;
}

int main()
{
  WSADATA wsaData;
  WORD version = MAKEWORD(2, 2);

  if (WSAStartup(version, &wsaData) != 0)
  {
    printf("WSAStartup failed.\n");
    return 1;
  }

  SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);
  if (serverSock == INVALID_SOCKET)
  {
    printf("Socket creation failed: %d\n", WSAGetLastError());
    WSACleanup();
    return 1;
  }

  sockaddr_in serverAddr = {};
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_addr.s_addr = INADDR_ANY;
  serverAddr.sin_port = htons(40842);
  if (bind(serverSock, (sockaddr *)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
  {
    printf("Bind failed: %d\n", WSAGetLastError());
    closesocket(serverSock);
    WSACleanup();
    return 1;
  }

  if (listen(serverSock, 3) == SOCKET_ERROR)
  {
    printf("Listen failed: %d\n", WSAGetLastError());
    closesocket(serverSock);
    WSACleanup();
    return 1;
  }
  printf("Server is waiting for clients...\n");

  while (TRUE)
  {
    sockaddr_in clientAddr = {};
    int addrLen = sizeof(clientAddr);
    SOCKET clientSock = accept(serverSock, (sockaddr *)&clientAddr, &addrLen);
    if (clientSock == INVALID_SOCKET)
    {
      printf("Accept failed: %d\n", WSAGetLastError());
      continue;
    }

    HANDLE thread = CreateThread(NULL, 0, ClientThread, (LPVOID)(UINT_PTR)clientSock, 0, NULL);
    if (thread == NULL)
    {
      printf("Thread creation failed: %lu\n", GetLastError());
      closesocket(clientSock);
    }
    else
    {
      CloseHandle(thread);
    }
  }

  closesocket(serverSock);
  WSACleanup();

  return 0;
}
