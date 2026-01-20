#include "SharedData.h"

void ThreadSafeData::updateData(SharedDataStruct input_data) {
    std::lock_guard<std::mutex> lock(m_mutex);

    // copy the input data into shared struct
    m_sharedData = input_data;

    // announce that new data is available
    m_newDataAvailable = true;
}

SharedDataStruct ThreadSafeData::getData() {
    std::lock_guard<std::mutex> lock(m_mutex);

    // announce you read the data
    m_newDataAvailable = false;

    // returns the shared struct
    return m_sharedData;
}
