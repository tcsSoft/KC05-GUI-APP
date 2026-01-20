#include "GUIClass.h"
#include <QDebug>
#include <QCoreApplication>
#include <QThread>
#include <iostream>
#include <QTime>
#include <QString>
#include "toml.hpp"
#include "spdlog/spdlog.h"
#include <QDate>
#include <chrono>

GUIClass::GUIClass(ThreadSafeData& sharedData, QObject* parent)
    : QObject(parent)
    , m_sharedData(sharedData)
    , m_running(false)
    , m_stopRequested(false)
{
    spdlog::debug("GUI Class initialized - continuous checking mode");
}

GUIClass::~GUIClass()
{
    stop();
}

void GUIClass::start()
{
    if (m_running) {
        return;
    }

    m_running = true;
    m_stopRequested = false;

    // Start the continuous checking
    runContinuousCheck();

    spdlog::debug("GUI continuous checking started");
}

void GUIClass::stop()
{
    if (!m_running) {
        return;
    }

    m_stopRequested = true;
    m_running = false;

    spdlog::debug("GUI continuous checking stopped");
}

void GUIClass::runContinuousCheck()
{
    QTime timeNow = QTime::currentTime();
    QTime timeLast = QTime::currentTime();

#ifndef _WIN32
    spdlog::debug("Using linux //usr/local/tcs/kc05_gui/configGUI.toml config path");
    auto configFile = toml::parse("/usr/local/tcs/kc05_gui/configGUI.toml");
#else
    spdlog::debug("Using windows config path");
    auto configFile = toml::parse("C://Users//SERWISK//Desktop//KC05//kc05gui//Nowe GUI - QT//configGUI.toml");
#endif

    std::string currentDebugText = "";

    while (!m_stopRequested) {
        // Check for new data from backend
        if (m_sharedData.hasNewData()) {
            SharedDataStruct currentData = m_sharedData.getData();

            // Update GUI with new data
            spdlog::debug("GUI: New data received - overlayColor: {}, mainText: {}, debugText: {}, backgroundMode: {}",
                          currentData.overlayColor,
                          currentData.mainText,
                          currentData.debugText,
                          currentData.backgroundMode);

            // Check exit flag
            if (currentData.exitFlag) {
                spdlog::debug("GUI: Exit flag received - stopping GUI");

                emit exitApplicationSignal();
                break;
            }

            // Check main text
            if (!currentData.mainText.empty())
            {
                emit updateMainText(QString::fromStdString(currentData.mainText));
            }

            // Check debug text
            if(currentData.debugText != currentDebugText)
            {
                currentDebugText = currentData.debugText;
                emit updateDebugText(QString::fromStdString(currentData.debugText));
            }

            // Overlay color handling
            if(currentData.overlayColor == RED_OVERLAY)
            {
                // Handle red overlay
                emit updateOverlayColor(RED_OVERLAY);
            }
            else if(currentData.overlayColor == GREEN_OVERLAY)
            {
                // Handle green overlay
                emit updateOverlayColor(GREEN_OVERLAY);
            }
            else if(currentData.overlayColor == NO_OVERLAY)
            {
                // Handle no overlay
                emit updateOverlayColor(NO_OVERLAY);
            }
            else
            {
                // No overlay
                emit updateOverlayColor(NO_OVERLAY);
            }

            // Handle background mode
            if(currentData.backgroundMode == 0) 
            {
                std::string defaultBackgroundPath;

                // check the season to set appropriate background
                QDate currentDate = QDate::currentDate();
                int currentMonth = currentDate.month();
                int currentDay = currentDate.day();

                // Funkcja pomocnicza do pobrania miesiąca i dnia z TOML
                auto getMonthDay = [&](const std::string& seasonKey) -> std::pair<int, int> {
                    auto time_point = toml::find<std::chrono::system_clock::time_point>(configFile, "sezonDates", seasonKey);
                    std::time_t time_t = std::chrono::system_clock::to_time_t(time_point);
                    QDate date = QDateTime::fromSecsSinceEpoch(time_t).date();
                    return std::make_pair(date.month(), date.day());
                };

                // Pobierz daty sezonów (tylko miesiąc i dzień) - C++11 style
                std::pair<int, int> christmassDate = getMonthDay("CHRISTMASS_START_DATE");
                int christmassMonth = christmassDate.first;
                int christmassDay = christmassDate.second;

                std::pair<int, int> springDate = getMonthDay("SPRING_START_DATE");
                int springMonth = springDate.first;
                int springDay = springDate.second;

                std::pair<int, int> summerDate = getMonthDay("SUMMER_START_DATE");
                int summerMonth = summerDate.first;
                int summerDay = summerDate.second;

                std::pair<int, int> fallDate = getMonthDay("FALL_START_DATE");
                int fallMonth = fallDate.first;
                int fallDay = fallDate.second;

                // Funkcja pomocnicza do porównywania dat (tylko miesiąc i dzień)
                auto isDateAfterOrEqual = [](int currentMonth, int currentDay, int targetMonth, int targetDay) -> bool {
                    if (currentMonth > targetMonth) return true;
                    if (currentMonth == targetMonth && currentDay >= targetDay) return true;
                    return false;
                };

                auto isDateBefore = [](int currentMonth, int currentDay, int targetMonth, int targetDay) -> bool {
                    if (currentMonth < targetMonth) return true;
                    if (currentMonth == targetMonth && currentDay < targetDay) return true;
                    return false;
                };

                // Sprawdź sezon (uwzględniając przejście przez nowy rok)
                if (isDateAfterOrEqual(currentMonth, currentDay, christmassMonth, christmassDay) || 
                    isDateBefore(currentMonth, currentDay, springMonth, springDay)) 
                {
                    // Christmass season (od grudnia do marca)
                    defaultBackgroundPath = toml::find<std::string>(configFile, "paths", "CHRISTMASS_BACKGROUND_PATH");
                }
                else if (isDateAfterOrEqual(currentMonth, currentDay, springMonth, springDay) && 
                        isDateBefore(currentMonth, currentDay, summerMonth, summerDay)) 
                {
                    // Spring season
                    defaultBackgroundPath = toml::find<std::string>(configFile, "paths", "SPRING_BACKGROUND_PATH");
                }
                else if (isDateAfterOrEqual(currentMonth, currentDay, summerMonth, summerDay) && 
                        isDateBefore(currentMonth, currentDay, fallMonth, fallDay)) 
                {
                    // Summer season
                    defaultBackgroundPath = toml::find<std::string>(configFile, "paths", "SUMMER_BACKGROUND_PATH");
                }
                else if (isDateAfterOrEqual(currentMonth, currentDay, fallMonth, fallDay) && 
                        isDateBefore(currentMonth, currentDay, christmassMonth, christmassDay)) 
                {
                    // Fall season
                    defaultBackgroundPath = toml::find<std::string>(configFile, "paths", "FALL_BACKGROUND_PATH");
                }
                else 
                {
                    // Fallback to default
                    defaultBackgroundPath = toml::find<std::string>(configFile, "paths", "CHRISTMASS_BACKGROUND_PATH");
                }

                emit updateBackgroundImage(QString::fromStdString(defaultBackgroundPath)); // Default background
                emit updateBannerVisibility(true); // Show banner on default background 
            }
            else if(currentData.backgroundMode == 1)
            {
                std::string introBackgroundPath = toml::find<std::string>(configFile, "paths", "INTRO_BACKGROUND_PATH");
                emit updateBackgroundImage(QString::fromStdString(introBackgroundPath)); // Intro screen
                emit updateBannerVisibility(false); // Hide banner on intro screen
            }
        }


        // Update timer
        timeNow = QTime::currentTime();
        if(timeNow != timeLast)
        {
            timeLast = timeNow;
            emit updateTimerString(timeNow.toString("HH:mm:ss"));
        }

        // Allow other events to process
        QCoreApplication::processEvents();

        // Small yield to prevent 100% CPU usage
        QThread::msleep(10); // 10 ms delay
    }
}
