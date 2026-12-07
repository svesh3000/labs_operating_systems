#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>

int main(int argc, char * argv[])
{
  WSADATA wsaData;
  WORD version = MAKEWORD(2, 2);
  if (WSAStartup(version, &wsaData) != 0)
  {
    printf("WSAStartup failed: %d\n", WSAGetLastError());
    return 1;
  }

  SOCKET clientSock = socket(AF_INET, SOCK_STREAM, 0);
  if (clientSock == INVALID_SOCKET)
  {
    printf("Socket creation failed: %d\n", WSAGetLastError());
    WSACleanup();
    return 1;
  }

  const char * serverIP = argc > 1 ? argv[1] : "127.0.0.1";
  sockaddr_in serverAddr = {};
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_port = htons(40842);
  if (InetPtonA(AF_INET, serverIP, &serverAddr.sin_addr) != 1)
  {
    printf("Invalid server IP address.\n");
    closesocket(clientSock);
    WSACleanup();
    return 1;
  }

  printf("Connecting to server %s...\n", serverIP);
  if (connect(clientSock, (sockaddr *)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
  {
    printf("Connect failed: %d\n", WSAGetLastError());
    closesocket(clientSock);
    WSACleanup();
    return 1;
  }
  printf("Connected to server.\n");

  char buffer[256] = {};
  int bytesReceived = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
  if (bytesReceived > 0)
  {
    buffer[bytesReceived] = '\0';
    printf("Server message: %s\n", buffer);

    const char * response = "Hello from client!";
    if (send(clientSock, response, (int)strlen(response), 0) == SOCKET_ERROR)
    {
      printf("Send failed: %d\n", WSAGetLastError());
    }
    else
    {
      printf("Response sent: %s\n", response);
    }
  }
  else if (bytesReceived == 0)
  {
    printf("Server disconnected.\n");
  }
  else
  {
    printf("Receive failed: %d\n", WSAGetLastError());
  }

  closesocket(clientSock);
  WSACleanup();

  return 0;
}
