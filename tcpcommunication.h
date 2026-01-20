#ifndef TCPCOMMUNICATION_H
#define TCPCOMMUNICATION_H

#include <vector>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET SOCKET_TYPE;
#else
typedef int SOCKET_TYPE;
#endif

class TCPCommunication
{
public:
    TCPCommunication();
    ~TCPCommunication();

    bool startServer(int port);
    void stopServer();
    std::vector<unsigned char> waitForClientAndReceive();
    std::string getClientIP() const { return m_clientIP; }
    bool isServerRunning() const { return m_serverRunning; }

private:
    bool setupServerSocket();
    bool bindServer(int port);
    bool startListening();
    void cleanup();
    void closeSocket(SOCKET_TYPE socket);

private:
    SOCKET_TYPE m_serverSocket;
    bool m_serverRunning;
    std::string m_clientIP;

#ifdef _WIN32
    bool m_wsaInitialized;
#endif
};

#endif // TCPCOMMUNICATION_H
