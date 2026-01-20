#ifndef KC_5GUIPACKETS_H
#define KC_5GUIPACKETS_H

#include <vector>

enum class KC05Command : unsigned char {
    // GUI Drawing Commands
    DRAW_INTRO_SCREEN = 0x09,
    DRAW_IDLE_SCREEN = 0x10,
    DRAW_VALID_SCREEN = 0x11,
    DRAW_LOCKED_SCREEN = 0x12,
    DRAW_NOT_VALID_SCREEN = 0x13,

    // Other commands
    UPDATE_READER_STATUS = 0xBB,

    // Program control
    EXIT_GUI_APP = 0xAA
};


enum class KC05Status : unsigned char {
    // Basic reader app statuses
    STATUS_OK = 0x00,
    STATUS_LOST_COMMS = 0x01,
    STATUS_RFID_ERROR = 0x02,
    STATUS_QR_ERROR = 0x04,
    STATUS_GPIO_ERROR = 0x08,
    STATUS_TEMP_HIGH = 0x10,
    STATUS_TEMP_LOW = 0x20,
    STATUS_APP_ERROR = 0x40
};

class KC05GUIPackets
{
public:
    struct KC05_gui_packet {
        unsigned char length;
        unsigned char command;
        std::vector<unsigned char> payload;
    };

    KC05GUIPackets();

    KC05_gui_packet KC05_deserialize_packet(std::vector<unsigned char> received_data);
    std::vector<unsigned char> KC05_serialize_packet(KC05_gui_packet packet_to_send);
};

#endif // KC_5GUIPACKETS_H
