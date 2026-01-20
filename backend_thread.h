#ifndef BACKEND_THREAD_H
#define BACKEND_THREAD_H

#include <vector>
#include <thread>
#include <atomic>

#include "kc05guipackets.h"
#include "tcpcommunication.h"
#include "SharedData.h"
#include "kc05guipackets.h"

class BackendThread
{
public:
    BackendThread(ThreadSafeData& sharedData);
    ~BackendThread();

    void start();
    void stop();
    bool isRunning() const { return m_running; }

private:
    void run();
    SharedDataStruct resolveCommands(KC05GUIPackets::KC05_gui_packet receivedPacket); // resolve the data received from TCP -> set the m_sharedData fields correctly
    std::string parseStatusFlags(std::vector<unsigned char> statusByte);
    std::string parsePayloadText(const std::vector<unsigned char>& payload);

    std::thread m_thread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stopRequested{false};
    ThreadSafeData& m_sharedData;

    TCPCommunication tcpCommunication;
};

#endif // BACKEND_THREAD_H
