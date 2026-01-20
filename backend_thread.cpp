#include "backend_thread.h"
#include <chrono>
#include <thread>
#include "spdlog/spdlog.h"
#include "toml.hpp"

BackendThread::BackendThread(ThreadSafeData& sharedData)
    : m_sharedData(sharedData) {
}

BackendThread::~BackendThread() {
    stop();
}

void BackendThread::start() {
    if (m_running) return;

    // TOML configuration loading
#ifndef _WIN32
    auto configFile = toml::parse("/usr/local/tcs/kc05_gui/configGUI.toml");
#else
    auto configFile = toml::parse("C://Users//SERWISK//Desktop//KC05//kc05gui//Nowe GUI - QT//configGUI.toml");
#endif

    int tcpPort = toml::find_or<int>(configFile, "tcsConnection", "TCP_PORT", 1010);

    // Initialize the TCP communication
    tcpCommunication.startServer(tcpPort);
    if(!tcpCommunication.isServerRunning())
    {
        spdlog::error("TCP server not running!");
        return;
    }

    m_stopRequested = false;
    spdlog::debug("Starting backend thread");
    m_thread = std::thread(&BackendThread::run, this);
    m_running = true;
}

void BackendThread::stop() {
    if (!m_running) return;

    m_stopRequested = true;
    if (m_thread.joinable()) {
        m_thread.join();
    }
    m_running = false;
}



std::string BackendThread::parseStatusFlags(std::vector<unsigned char> statusByte) {
    std::string outStatus = "";

    // Check if vector has at least one element
    if (statusByte.empty()) {
        return "NO_STATUS";
    }

    // Use the first byte from the vector
    unsigned char status = statusByte[0];

    if (status & static_cast<unsigned char>(KC05Status::STATUS_OK)) {
        outStatus += ""; // No error, nothing to display
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_LOST_COMMS)) {
        outStatus += "LOST_COMMS ";
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_RFID_ERROR)) {
        outStatus += "RFID_ERROR ";
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_QR_ERROR)) {
        outStatus += "QR_ERROR ";
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_GPIO_ERROR)) {
        outStatus += "GPIO_ERROR ";
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_TEMP_HIGH)) {
        outStatus += "TEMP_HIGH ";
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_TEMP_LOW)) {
        outStatus += "TEMP_LOW ";
    }
    if (status & static_cast<unsigned char>(KC05Status::STATUS_APP_ERROR)) {
        outStatus += "APP_ERROR ";
    }

    // Remove trailing space if any
    if (!outStatus.empty() && outStatus.back() == ' ') {
        outStatus.pop_back();
    }

    return outStatus;
}



std::string BackendThread::parsePayloadText(const std::vector<unsigned char>& payload)
{
    // Convert payload bytes to string
    std::string result(payload.begin(), payload.end());
    spdlog::debug("Parsed payloadl: {}", result);

    return result;
}


SharedDataStruct BackendThread::resolveCommands(KC05GUIPackets::KC05_gui_packet receivedPacket)
{
    spdlog::debug("Resolving received command");
    spdlog::debug("Received command: {}", receivedPacket.command);
    //spdlog::debug("Received payload: {}", receivedPacket.payload); // Have to parse to string

    SharedDataStruct tempStruct{};
    static std::string currentDebugText = "";

#ifndef _WIN32
    auto configFile = toml::parse("/usr/local/tcs/kc05_gui/configGUI.toml");
#else
    auto configFile = toml::parse("C://Users//SERWISK//Desktop//KC05//kc05gui//Nowe GUI - QT//configGUI.toml");
#endif

    // Fill in the tempStruct based on the received command
    if(receivedPacket.command == static_cast<unsigned char>(KC05Command::DRAW_INTRO_SCREEN)) {
        spdlog::debug("Processing DRAW_INTRO_SCREEN command");

        tempStruct.backgroundMode = 1; // Intro screen mode
        tempStruct.overlayColor = NO_OVERLAY;

        std::string introText = toml::find_or<std::string>(configFile, "textStrings", "INTRO_TEXT", "Proszę czekać...");
        tempStruct.mainText = introText; 
    }
    else if(receivedPacket.command == static_cast<unsigned char>(KC05Command::DRAW_IDLE_SCREEN)) {
        spdlog::debug("Processing DRAW_IDLE_SCREEN command");

        tempStruct.backgroundMode = 0; // Idle screen mode
        tempStruct.overlayColor = NO_OVERLAY;

        std::string idleText = toml::find_or<std::string>(configFile, "textStrings", "CENTER_TEXT", "Proszę zeskanować bilet.");
        tempStruct.mainText = idleText;
    }
    else if(receivedPacket.command == static_cast<unsigned char>(KC05Command::DRAW_VALID_SCREEN)) {
        spdlog::debug("Processing DRAW_VALID_SCREEN command");

        tempStruct.backgroundMode = 0; // Idle screen mode
        tempStruct.overlayColor = GREEN_OVERLAY;
        tempStruct.mainText = parsePayloadText(receivedPacket.payload);
    }
    else if(receivedPacket.command == static_cast<unsigned char>(KC05Command::DRAW_LOCKED_SCREEN)) {
        spdlog::debug("Processing DRAW_LOCKED_SCREEN command");

        tempStruct.backgroundMode = 0; // Idle screen mode
        tempStruct.overlayColor = RED_OVERLAY;
        std::string lockedText = toml::find_or<std::string>(configFile, "textStrings", "LOCKED_TEXT", "Czytnik zablokowany.");
        tempStruct.mainText = lockedText;
    }
    else if(receivedPacket.command == static_cast<unsigned char>(KC05Command::DRAW_NOT_VALID_SCREEN)) {
        spdlog::debug("Processing DRAW_NOT_VALID_SCREEN command");

        tempStruct.backgroundMode = 0; // Idle screen mode
        tempStruct.overlayColor = RED_OVERLAY;
        tempStruct.mainText = parsePayloadText(receivedPacket.payload);
    }
    else if(receivedPacket.command == static_cast<unsigned char>(KC05Command::EXIT_GUI_APP)) {
        spdlog::debug("Processing EXIT_GUI_APP command");
     
        tempStruct.exitFlag = true;
    }
    else if(receivedPacket.command == static_cast<unsigned char>(KC05Command::UPDATE_READER_STATUS)) {
        spdlog::debug("Processing UPDATE_READER_STATUS command");

        if(currentDebugText != parseStatusFlags(receivedPacket.payload))
        {
            currentDebugText = parseStatusFlags(receivedPacket.payload);
            tempStruct.debugText = currentDebugText;
        }
    }
    else {
        // Unknown command
        spdlog::warn("Received unknown command: {}", receivedPacket.command);
    }

    tempStruct.debugText = currentDebugText;

    return tempStruct;
}




void BackendThread::run() {
    spdlog::debug("BackedThread running now");

    KC05GUIPackets kc05Packet;

    while (!m_stopRequested) {
        // Get the tcp data
        spdlog::debug("Waiting for packets");
        std::vector<unsigned char> receivedData = tcpCommunication.waitForClientAndReceive();

        // Parse the input data
        KC05GUIPackets::KC05_gui_packet receivedPacket = kc05Packet.KC05_deserialize_packet(receivedData);
        spdlog::debug("Received command: {}", receivedPacket.command);

        // Check the received packet
        SharedDataStruct tempStruct = resolveCommands(receivedPacket);

        // Update shared data
        m_sharedData.updateData(tempStruct);

        spdlog::debug("Backend: updated data");

        std::this_thread::sleep_for(std::chrono::milliseconds(10)); 
    }
}
