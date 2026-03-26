#include "BrowserWindow.h"
#include <QDebug>
#include "CEFBridge.h"

BrowserWindow::BrowserWindow(QObject *parent)
    : QObject(parent)
{
}

void BrowserWindow::navigate(const QString &url)
{
    m_url = url;
    qDebug() << "Navigate to:" << url;
    emit urlChanged(url);
    // Forward navigation to CEF bridge (stub)
    CEFBridge::instance()->navigate(url);
}
