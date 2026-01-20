#ifndef SHAREDDATA_H
#define SHAREDDATA_H

#include <string>
#include <mutex>
#include <atomic>

enum GUI_OVERLAY_COLOR
{
    NO_OVERLAY = 0,
    RED_OVERLAY = 1,
    GREEN_OVERLAY = 2,
};

struct SharedDataStruct {
    int overlayColor; // GUI OVERLAY COLOR
    int backgroundMode; // Default background or intro sreen
    std::string mainText; // Main text to display
    std::string debugText; // Debug/status text
    bool exitFlag{false}; // Flag to indicate exit command
};

class ThreadSafeData {
public:
    // Write data from backend thread
    void updateData(SharedDataStruct input_data);

    // Read data from GUI thread
    SharedDataStruct getData();

    // Check if new data is available
    bool hasNewData() const { return m_newDataAvailable; }

private:
    mutable std::mutex m_mutex;
    SharedDataStruct m_sharedData;
    std::atomic<bool> m_newDataAvailable{false};
};

#endif // SHAREDDATA_H
