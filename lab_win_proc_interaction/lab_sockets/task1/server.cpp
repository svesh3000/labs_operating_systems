#include <stdio.h>
#include <string.h>
#include <winsock2.h>

int main()
{
  WSADATA wsaData;
  WORD version = MAKEWORD(2, 2);

  int result = WSAStartup(version, &wsaData);
  if (result != 0)
  {
    printf("WSAStartup failed: %d\n", result);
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
  printf("Server is waiting for a client...\n");

  sockaddr_in clientAddr = {};
  int addrLen = sizeof(clientAddr);
  SOCKET clientSock = accept(serverSock, (sockaddr *)&clientAddr, &addrLen);
  if (clientSock == INVALID_SOCKET)
  {
    printf("Accept failed: %d\n", WSAGetLastError());
    closesocket(serverSock);
    WSACleanup();
    return 1;
  }
  printf("Client connected.\n");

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
  closesocket(serverSock);
  WSACleanup();

  return 0;
}
