#ifndef GUICLASS_H
#define GUICLASS_H

#include "SharedData.h"
#include <QObject>
#include <QThread>
#include <QString>

class GUIClass : public QObject
{
    Q_OBJECT

public:
    explicit GUIClass(ThreadSafeData& sharedData, QObject* parent = nullptr);
    ~GUIClass();

public slots:
    void start();
    void stop();
    bool isRunning() const { return m_running; }

signals:
    void updateDebugText(const QString& text);
    void updateTimerString(const QString& text);
    void updateMainText(const QString& text);
    void exitApplicationSignal();
    void updateOverlayColor(int color);
    void updateBackgroundImage(const QString& backgroundPath);
    void updateBannerVisibility(bool visible);

private:
    void runContinuousCheck();

    ThreadSafeData& m_sharedData;
    bool m_running;
    bool m_stopRequested;
};

#endif // GUICLASS_H
