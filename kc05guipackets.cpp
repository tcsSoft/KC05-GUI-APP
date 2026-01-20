#include "kc05guipackets.h"
#include "spdlog/spdlog.h"

KC05GUIPackets::KC05GUIPackets()
{
    // Nothing to do here
}

KC05GUIPackets::KC05_gui_packet KC05GUIPackets::KC05_deserialize_packet(std::vector<unsigned char> received_data)
{
    KC05_gui_packet packet;

    // Check if we have at least the minimum packet size (length + command = 2 bytes)
    if (received_data.size() < 2) {
        spdlog::error("Packet too small - minimum 2 bytes required");
        return packet;
    }

    // Extract length (first byte)
    packet.length = received_data[0];

    // Verify that the received data size matches the length field
    if (received_data.size() != packet.length) {
        spdlog::error("Packet length field does not match actual data size");
        return packet;
    }

    // Extract command (second byte)
    packet.command = received_data[1];

    // Extract payload (bytes after command)
    // Payload starts at index 2 and goes until length-1
    size_t payload_size = packet.length - 2; // total length minus (length + command)
    if (payload_size > 0) {
        packet.payload.resize(payload_size);
        for (size_t i = 0; i < payload_size; ++i) {
            packet.payload[i] = received_data[2 + i];
        }
    } else {
        packet.payload.clear();
    }

    return packet;
}

std::vector<unsigned char> KC05GUIPackets::KC05_serialize_packet(KC05_gui_packet packet_to_send)
{
    std::vector<unsigned char> serialized_data;

    // Calculate total packet length: 1 (length byte) + 1 (command) + payload size
    unsigned char total_length = 2 + static_cast<unsigned char>(packet_to_send.payload.size());

    // Verify that the length field matches the actual packet size
    if (packet_to_send.length != total_length) {
        spdlog::error("Packet length field does not match actual packet structure");
        return serialized_data;
    }

    // Reserve space for efficiency
    serialized_data.reserve(total_length);

    // Add length byte
    serialized_data.push_back(total_length);

    // Add command byte
    serialized_data.push_back(packet_to_send.command);

    // Add payload bytes
    serialized_data.insert(serialized_data.end(),
                           packet_to_send.payload.begin(),
                           packet_to_send.payload.end());

    return serialized_data;
}
