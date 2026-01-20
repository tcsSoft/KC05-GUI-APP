#include "TCPCommunication.h"
#include <cstring>
#include <iostream>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

// Define Windows version constants if not already defined
#ifndef _WIN32_WINNT_WIN8
#define _WIN32_WINNT_WIN8 0x0602
#endif
#else
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/socket.h>
#endif

TCPCommunication::TCPCommunication()
    :
#ifdef _WIN32
    m_serverSocket(INVALID_SOCKET),
    m_wsaInitialized(false),
#else
    m_serverSocket(-1),
#endif
    m_serverRunning(false)
{
#ifdef _WIN32
    // Initialize Winsock on Windows
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed" << std::endl;
    } else {
        m_wsaInitialized = true;
    }
#endif
}

TCPCommunication::~TCPCommunication()
{
    cleanup();
#ifdef _WIN32
    if (m_wsaInitialized) {
        WSACleanup();
    }
#endif
}

bool TCPCommunication::startServer(int port)
{
    if (m_serverRunning) {
        return false;
    }

    if (!setupServerSocket()) {
        return false;
    }

    if (!bindServer(port)) {
        closeSocket(m_serverSocket);
        return false;
    }

    if (!startListening()) {
        closeSocket(m_serverSocket);
        return false;
    }

    m_serverRunning = true;
    return true;
}

void TCPCommunication::stopServer()
{
    cleanup();
}

std::vector<unsigned char> TCPCommunication::waitForClientAndReceive()
{
    std::vector<unsigned char> data;

    if (!m_serverRunning) {
        return data;
    }

    // Accept client connection
#ifdef _WIN32
    sockaddr_in cli{};
    int clilen = sizeof(cli);
    SOCKET cli_fd = accept(m_serverSocket, reinterpret_cast<sockaddr*>(&cli), &clilen);
    if (cli_fd == INVALID_SOCKET) {
        std::cerr << "accept failed: " << WSAGetLastError() << std::endl;
        return data;
    }
#else
    sockaddr_in cli{};
    socklen_t clilen = sizeof(cli);
    int cli_fd = ::accept(m_serverSocket, reinterpret_cast<sockaddr*>(&cli), &clilen);
    if (cli_fd < 0) {
        perror("accept");
        return data;
    }
#endif

    // Get client IP - UNIVERSAL SOLUTION
    char ip[INET_ADDRSTRLEN]{};

#ifdef _WIN32
    // Universal Windows solution that works on all versions
    const char* ip_str = inet_ntoa(cli.sin_addr);
    if (ip_str) {
        strncpy(ip, ip_str, sizeof(ip) - 1);
        ip[sizeof(ip) - 1] = '\0';
    } else {
        strcpy(ip, "unknown");
    }
#else
    ::inet_ntop(AF_INET, &cli.sin_addr, ip, sizeof(ip));
#endif

    m_clientIP = std::string(ip);
    std::cout << "Connection from: " << m_clientIP << std::endl;

    // Receive data
    data.reserve(1024);
    char buf[1024];

    while (true) {
#ifdef _WIN32
        int n = recv(cli_fd, buf, sizeof(buf), 0);
        if (n > 0) {
            data.insert(data.end(), buf, buf + n);
        } else if (n == 0) {
            // Client closed connection
            break;
        } else {
            std::cerr << "recv failed: " << WSAGetLastError() << std::endl;
            break;
        }
#else
        ssize_t n = ::recv(cli_fd, buf, sizeof(buf), 0);
        if (n > 0) {
            data.insert(data.end(), buf, buf + n);
        } else if (n == 0) {
            // Client closed connection
            break;
        } else {
            perror("recv");
            break;
        }
#endif
    }

    // Close client connection
    closeSocket(cli_fd);

    return data;
}

bool TCPCommunication::setupServerSocket()
{
#ifdef _WIN32
    m_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_serverSocket == INVALID_SOCKET) {
        std::cerr << "socket failed: " << WSAGetLastError() << std::endl;
        return false;
    }
#else
    m_serverSocket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (m_serverSocket < 0) {
        perror("socket");
        return false;
    }
#endif

    // Allow socket reuse
    int yes = 1;
#ifdef _WIN32
    if (setsockopt(m_serverSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes)) == SOCKET_ERROR) {
        std::cerr << "setsockopt failed: " << WSAGetLastError() << std::endl;
        return false;
    }
#else
    if (::setsockopt(m_serverSocket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) {
        perror("setsockopt");
        return false;
    }
#endif

    return true;
}

bool TCPCommunication::bindServer(int port)
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

#ifdef _WIN32
    if (bind(m_serverSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "bind failed: " << WSAGetLastError() << std::endl;
        return false;
    }
#else
    if (::bind(m_serverSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("bind");
        return false;
    }
#endif

    return true;
}

bool TCPCommunication::startListening()
{
#ifdef _WIN32
    if (listen(m_serverSocket, 1) == SOCKET_ERROR) {
        std::cerr << "listen failed: " << WSAGetLastError() << std::endl;
        return false;
    }
#else
    if (::listen(m_serverSocket, 1) < 0) {
        perror("listen");
        return false;
    }
#endif

    return true;
}

void TCPCommunication::cleanup()
{
    if (
#ifdef _WIN32
        m_serverSocket != INVALID_SOCKET
#else
        m_serverSocket >= 0
#endif
        ) {
        closeSocket(m_serverSocket);
#ifdef _WIN32
        m_serverSocket = INVALID_SOCKET;
#else
        m_serverSocket = -1;
#endif
    }
    m_serverRunning = false;
    m_clientIP.clear();
}

void TCPCommunication::closeSocket(SOCKET_TYPE socket)
{
#ifdef _WIN32
    closesocket(socket);
#else
    ::close(socket);
#endif
}
