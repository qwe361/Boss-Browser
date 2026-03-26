#include "SettingsManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QDebug>
#include <QDesktopServices>
#include <QUrl>

DownloadManager* DownloadManager::s_instance = nullptr;
SettingsManager* SettingsManager::s_instance = nullptr;

DownloadManager::DownloadManager(QObject *parent)
    : QObject(parent)
{
    m_downloadPath = QDir::homePath() + "/Downloads/SleekBrowser";
    QDir().mkpath(m_downloadPath);
}

DownloadManager* DownloadManager::instance()
{
    if (!s_instance)
        s_instance = new DownloadManager();
    return s_instance;
}

void DownloadManager::startDownload(const QString &url, const QString &filename,
                                     const QString &mimeType, qint64 totalBytes)
{
    int id = m_nextId++;
    QString fullPath = m_downloadPath + "/" + filename;
    
    DownloadItem* item = new DownloadItem(id, url, filename, mimeType, totalBytes, this);
    m_downloads.append(item);
    
    emit downloadsChanged();
    emit downloadStarted(id, filename);
    
    qDebug() << "Download started:" << url << "->" << fullPath;
}

void DownloadManager::cancelDownload(int id)
{
    for (DownloadItem* item : m_downloads) {
        if (item->id() == id) {
            item->setState(DownloadItem::Canceled);
            emit downloadsChanged();
            break;
        }
    }
}

void DownloadManager::pauseDownload(int id)
{
    Q_UNUSED(id);
}

void DownloadManager::resumeDownload(int id)
{
    Q_UNUSED(id);
}

void DownloadManager::removeDownload(int id)
{
    for (int i = 0; i < m_downloads.size(); ++i) {
        if (m_downloads[i]->id() == id) {
            m_downloads.removeAt(i);
            emit downloadsChanged();
            break;
        }
    }
}

void DownloadManager::openDownload(int id)
{
    for (DownloadItem* item : m_downloads) {
        if (item->id() == id && item->state() == "completed") {
            QString path = m_downloadPath + "/" + item->filename();
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
            break;
        }
    }
}

void DownloadManager::showInFolder(int id)
{
    for (DownloadItem* item : m_downloads) {
        if (item->id() == id) {
            QString path = m_downloadPath + "/" + item->filename();
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).path()));
            break;
        }
    }
}

SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
{
    QString dataDir = QDir::homePath() + "/.sleekbrowser";
    QDir().mkpath(dataDir);
    m_settingsPath = dataDir + "/settings.json";
    load();
}

SettingsManager* SettingsManager::instance()
{
    if (!s_instance)
        s_instance = new SettingsManager();
    return s_instance;
}

void SettingsManager::load()
{
    QFile file(m_settingsPath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject())
        return;

    QJsonObject obj = doc.object();
    
    m_javascriptEnabled = obj.value("javascriptEnabled").toBool(true);
    m_imagesEnabled = obj.value("imagesEnabled").toBool(true);
    m_cookiesEnabled = obj.value("cookiesEnabled").toBool(true);
    m_localStorageEnabled = obj.value("localStorageEnabled").toBool(true);
    m_doNotTrack = obj.value("doNotTrack").toBool(false);
    m_defaultZoom = obj.value("defaultZoom").toInt(100);
    m_defaultSearchEngine = obj.value("defaultSearchEngine").toString("duckduckgo");
    m_safeBrowsingEnabled = obj.value("safeBrowsingEnabled").toBool(true);
    m_hardwareAcceleration = obj.value("hardwareAcceleration").toBool(true);
    m_pinchEnabled = obj.value("pinchEnabled").toBool(true);
}

void SettingsManager::save()
{
    QFile file(m_settingsPath);
    if (!file.open(QIODevice::WriteOnly))
        return;

    QJsonObject obj;
    obj["javascriptEnabled"] = m_javascriptEnabled;
    obj["imagesEnabled"] = m_imagesEnabled;
    obj["cookiesEnabled"] = m_cookiesEnabled;
    obj["localStorageEnabled"] = m_localStorageEnabled;
    obj["doNotTrack"] = m_doNotTrack;
    obj["defaultZoom"] = m_defaultZoom;
    obj["defaultSearchEngine"] = m_defaultSearchEngine;
    obj["safeBrowsingEnabled"] = m_safeBrowsingEnabled;
    obj["hardwareAcceleration"] = m_hardwareAcceleration;
    obj["pinchEnabled"] = m_pinchEnabled;

    file.write(QJsonDocument(obj).toJson());
    file.close();
}