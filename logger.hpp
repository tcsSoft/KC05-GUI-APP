#ifndef _WIN32
#pragma once
#include "config.hpp"
#include "spdlog/spdlog.h"

namespace tcs {
void initLogger(config::LogConsole consoleConfig, config::LogFile fileConfig);
} // namespace tcs
#endif
