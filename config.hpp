#pragma once
#include <string>

namespace tcs {
namespace config {

struct LogFile {
    bool enabled{false};
    std::string level{};
    std::string path{};
    std::string device{};
};

struct LogConsole {
    bool enabled{true};
    std::string level{"info"};
};

} // namespace config
} // namespace tcs
