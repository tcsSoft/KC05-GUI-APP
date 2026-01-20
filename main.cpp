#include <QApplication>
#include <QQmlApplicationEngine>

#include "backend_thread.h"
#include "GUIClass.h"
#include "SharedData.h"
#include <QObject>
#include <QDebug>
#include "logger.hpp"
#include "spdlog/spdlog.h"
#include <QDir>
#include <QQmlContext>
#include <QTime>
#include <QTimer>
#include "toml.hpp"


int main(int argc, char *argv[]) {
    // Initialize logger
#ifndef _WIN32
    //initLogger(config::LogConsole consoleConfig, config::LogFile fileConfig);
    const auto kLevelConsole = spdlog::level::debug;
    spdlog::default_logger()->set_level(kLevelConsole);
    spdlog::default_logger()->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%t] %^[%l]%$ %v");
#else
    const auto kLevelConsole = spdlog::level::debug;
    spdlog::default_logger()->set_level(kLevelConsole);
    spdlog::default_logger()->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%t] %^[%l]%$ %v");
#endif
    // Create QApplication FIRST
    QApplication app(argc, argv);

    // TOML configuration loading
#ifndef _WIN32
    spdlog::debug("Using linux /usr/local/tcs/kc05_gui/configGUI.toml config path");
    auto configFile = toml::parse("/usr/local/tcs/kc05_gui/configGUI.toml");
#else
    spdlog::debug("Using windows config path");
    auto configFile = toml::parse("C://Users//SERWISK//Desktop//KC05//kc05gui//Nowe GUI - QT//configGUI.toml");
#endif

    std::string appName = toml::find<std::string>(configFile, "textStrings", "APP_NAME");
    std::string appVersion = toml::find<std::string>(configFile, "textStrings", "APP_VERSION");
    std::string orgName = toml::find<std::string>(configFile, "textStrings", "ORG_NAME");

    // Set application properties
    app.setApplicationName(QString::fromStdString(appName));
    app.setApplicationVersion(QString::fromStdString(appVersion));
    app.setOrganizationName(QString::fromStdString(orgName));

    // Create QML engine
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));

    if (engine.rootObjects().isEmpty()) {
        spdlog::error("Failed to load QML interface!");
        return -1;
    }

    QObject* rootObject = engine.rootObjects().first();

    // Set the properties in QML to those from configGUI.toml
    std::string centerText = toml::find_or<std::string>(configFile, "textStrings", "CENTER_TEXT", "Default Center Text");
    std::string introText = toml::find_or<std::string>(configFile, "textStrings", "INTRO_TEXT", "Default Center Text");

    int centerTextFontSize = toml::find_or<int>(configFile, "guiConfig", "CENTER_TEXT_FONT_SIZE", 20);
    std::string centerTextColor = toml::find_or<std::string>(configFile, "guiConfig", "CENTER_TEXT_COLOR", "#FFFFFF");

    std::string backgroundPath = toml::find_or<std::string>(configFile, "paths", "INTRO_BACKGROUND_PATH", "qrc:/default_bg.png");
    //std::string logoPath = toml::find_or<std::string>(configFile, "paths", "LOGO_PATH", "qrc:/default_logo.png");
    std::string topBannerPath = toml::find_or<std::string>(configFile, "paths", "TOP_BANNER_PATH", "qrc:/default_banner.png");

    rootObject->setProperty("centerText", QString::fromStdString(introText));
    rootObject->setProperty("centerTextSize", centerTextFontSize);
    rootObject->setProperty("centerTextColor", QString::fromStdString(centerTextColor));
    rootObject->setProperty("backgroundImage", QString::fromStdString(backgroundPath));
    //rootObject->setProperty("logoImage", QString::fromStdString(logoPath));
    rootObject->setProperty("logoImage", QString::fromStdString(topBannerPath));

    // Create shared data
    ThreadSafeData sharedData;

    // Create and start backend thread (assuming it uses std::thread)
    BackendThread backendThread(sharedData);
    backendThread.start();

    // Create GUI worker and move it to a QThread
    QThread* guiThread = new QThread;
    GUIClass* guiWorker = new GUIClass(sharedData);
    guiWorker->moveToThread(guiThread);

    // Connect GUI signals to update QML
    // Debug Text Change
    QObject::connect(guiWorker, &GUIClass::updateDebugText, rootObject,
                     [rootObject](const QString& text) {
                        rootObject->setProperty("debugText", text);
                        spdlog::debug("QML Updated debugText: {}", text.toStdString());
                     });

    
    // Main Text Change
    QObject::connect(guiWorker, &GUIClass::updateMainText, rootObject,
                     [rootObject](const QString& text) {
                        rootObject->setProperty("centerText", text);
                        spdlog::debug("QML Updated mainText: {}", text.toStdString());
                     });


    // Timer string update
    QObject::connect(guiWorker, &GUIClass::updateTimerString, rootObject,
                     [rootObject](const QString& text) {
                        rootObject->setProperty("timerString", text);
                        //spdlog::debug("QML Updated timerString: {}", text.toStdString());
                     });

    
    // Overlay color update
    QObject::connect(guiWorker, &GUIClass::updateOverlayColor, rootObject,
                     [rootObject](int color) {
                        rootObject->setProperty("overlayMode", color);
                        if(color != NO_OVERLAY)
                        {
                            rootObject->setProperty("visibleArrow", false);
                        }
                        else
                        {
                            rootObject->setProperty("visibleArrow", true);
                        }
                        spdlog::debug("QML Updated overlayMode: {}", color);
                     });


    // Background image update
    QObject::connect(guiWorker, &GUIClass::updateBackgroundImage, rootObject,
                     [rootObject](const QString& backgroundPath) {
                        rootObject->setProperty("backgroundImage", backgroundPath);
                        spdlog::debug("QML Updated backgroundImage: {}", backgroundPath.toStdString());
                     });

    // Banner visibility update
    QObject::connect(guiWorker, &GUIClass::updateBannerVisibility, rootObject,
                     [rootObject](bool visible) {
                        rootObject->setProperty("visibleBanner", visible);
                        if (!visible)
                        {
                            rootObject->setProperty("visibleArrow", visible);
                        }
                        
                        spdlog::debug("QML Updated banner visibility: {}", visible);
                     });


    // Connect exit signal
    QObject::connect(guiWorker, &GUIClass::exitApplicationSignal, [&]() {
        spdlog::debug("Application shutting down...");

        // Stop backend thread
        backendThread.stop();

        // Stop GUI thread
        if (guiThread->isRunning()) {
            guiWorker->stop();
            guiThread->quit();
            guiThread->wait(1000); // Wait up to 1 second
        }

        QCoreApplication::quit();
    });


    // Connect thread cleanup
    QObject::connect(guiThread, &QThread::finished, guiWorker, &QObject::deleteLater);
    QObject::connect(guiThread, &QThread::finished, guiThread, &QObject::deleteLater);

    // Connect application shutdown
    QObject::connect(&app, &QApplication::aboutToQuit, [&]() {
        spdlog::debug("Application shutting down...");

        // Stop backend thread
        backendThread.stop();

        // Stop GUI thread
        if (guiThread->isRunning()) {
            guiWorker->stop();
            guiThread->quit();
            guiThread->wait(1000); // Wait up to 1 second
        }

        QCoreApplication::quit();
    });

    // Start the GUI thread
    guiThread->start();

    // Start the GUI worker using queued invocation
    QMetaObject::invokeMethod(guiWorker, "start", Qt::QueuedConnection);

    spdlog::debug("Main thread: All threads started successfully");

    // Start Qt event loop - this keeps the application running
    int result = app.exec();

    spdlog::debug("Application exited gracefully");
    return result;
}
