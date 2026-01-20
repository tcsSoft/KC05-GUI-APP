#ifndef _WIN32
/*
#include "logger.hpp"
#include "spdlog/cfg/env.h"
#include "spdlog/sinks/daily_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/stdout_sinks.h"
#include <filesystem>
#include <memory>
#include <string>
#include <sys/stat.h>

namespace fs = std::filesystem;

namespace tcs {

static constexpr auto kLogName = "kc05_gui";

static fs::path closestExistingParent(const fs::path &p) {
    if (fs::exists(p)) {
        return p;
    }

    fs::path current = p;
    while (!current.empty()) {
        if (fs::exists(current) && fs::is_directory(current)) {
            spdlog::debug("Found closest existing parent '{}'", current.string());
            return current;
        }

        // stop if root reached
        fs::path parent = current.parent_path();
        if (parent == current) {
            break;
        }
        current = parent;
    }
    spdlog::warn("No existing parent found for path '{}'", p.string());
    return {};
}

static bool isPathOnDevice(const fs::path &path, const fs::path &deviceNode) {
    spdlog::debug("Checking if path '{}' is on device '{}'", path.string(), deviceNode.string());
    fs::path checkPath = closestExistingParent(path);

    if (!fs::exists(checkPath)) {
        spdlog::warn("Path '{}' does not exist", checkPath.string());
        return false;
    }

    if (!fs::exists(deviceNode)) {
        spdlog::warn("Device node '{}' does not exist", deviceNode.string());
        return false;
    }

    struct ::stat stMount{};
    struct ::stat stDev{};

    // Stat the existing parent
    if (::stat(checkPath.c_str(), &stMount) != 0) {
        spdlog::warn("Cannot determine device for path '{}'", checkPath.string());
        return false;
    }

    // Stat the device node
    if (::stat(deviceNode.c_str(), &stDev) != 0) {
        spdlog::warn("Cannot determine device for node '{}'", deviceNode.string());
        return false;
    }

    // Compare device IDs
    bool result = (stMount.st_dev == stDev.st_rdev);
    spdlog::debug("Is path '{}' at device '{}': {}", checkPath.string(), deviceNode.string(), result ? "YES" : "NO");
    return result;
}

// TODO: error handling
void initLogger(config::LogConsole consoleConfig, config::LogFile fileConfig) {
    const auto kDevice = fs::path(fileConfig.device);
    // use canonical to get absolute path, weakly because it may not exist yet
    const auto kLogPath = fs::weakly_canonical(fs::path(fileConfig.path) / (std::string(kLogName) + ".log"));
    const auto kLevelConsole = spdlog::level::from_str(consoleConfig.level);
    const auto kLevelFile = spdlog::level::from_str(fileConfig.level);
    // use most verbose level for logger, limit for each sink seperately (console, log)
    constexpr auto kLevel = spdlog::level::trace;

    // spdlog::cfg::load_env_levels();

    // temporary logger config
    spdlog::default_logger()->set_level(kLevelConsole);
    spdlog::default_logger()->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%t] %^[%l]%$ %v");
    spdlog::log(spdlog::level::off,
                "log level: global={} console={} file={}",
                to_string_view(kLevel),
                to_string_view(kLevelConsole),
                to_string_view(kLevelFile));

    std::vector<spdlog::sink_ptr> sinks;

    if (fileConfig.enabled) {
        bool isSdCard = isPathOnDevice(kLogPath, kDevice);
        if (isSdCard) {
            auto file_sink = std::make_shared<spdlog::sinks::daily_file_sink_mt>(kLogPath.string(), 0, 0);
            file_sink->set_level(kLevelFile);
            sinks.push_back(file_sink);
        } else {
            spdlog::warn("SD card not mounted at '{}', File log sink DISABLED.", kLogPath.string());
        }
    } else {
        spdlog::warn("File log sink is DISABLED.");
    }

    if (consoleConfig.enabled) {
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_level(kLevelConsole);
        sinks.push_back(console_sink);
    } else {
        spdlog::warn("Console log sink will be DISABLED since now.");
    }

    // flush temporary logger
    spdlog::default_logger()->flush();

    // create final logger
    auto myLogger = std::make_shared<spdlog::logger>(kLogName, sinks.begin(), sinks.end());
    myLogger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%t] %^[%l]%$ %v");
    myLogger->set_level(kLevel);
    // myLogger->flush_on(kLevel);

    // make logger globally accessible
    spdlog::register_logger(myLogger);
    spdlog::set_default_logger(myLogger);

    // // Log beginning message with version info
    // myLogger->info("App started. Name: {}, Version: {} {}",
    //                tcs::version::kProjectNameStr,
    //                tcs::version::kProjectVersionStr,
    //                tcs::version::kGitCommitHashStr);
}

} // namespace tcs

*/
#endif
