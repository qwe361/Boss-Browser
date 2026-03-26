#include "AutoUpdateManager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QTimer>
#include <QDebug>

AutoUpdateManager* AutoUpdateManager::s_instance = nullptr;
PrivacyManager* PrivacyManager::s_instance = nullptr;

AutoUpdateManager* AutoUpdateManager::instance()
{
    if (!s_instance)
        s_instance = new AutoUpdateManager();
    return s_instance;
}

AutoUpdateManager::AutoUpdateManager(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
    , m_currentVersion("1.0.0")
    , m_updateUrl("https://sleekbrowser.example.com/api/updates/latest")
{
}

void AutoUpdateManager::checkForUpdates()
{
    if (m_status == Checking || m_status == Downloading)
        return;

    m_status = Checking;
    emit updateStatusChanged();

    QUrl url(m_updateUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QString("SleekBrowser/%1").arg(m_currentVersion));
    
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, &AutoUpdateManager::onReplyFinished);
    
    qDebug() << "AutoUpdate: Checking for updates...";
}

void AutoUpdateManager::onReplyFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply)
        return;

    if (reply->error() != QNetworkReply::NoError) {
        m_status = Error;
        emit error(reply->errorString());
        emit updateStatusChanged();
        reply->deleteLater();
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (doc.isObject()) {
        parseUpdateResponse(doc.object());
    } else {
        m_status = Error;
        emit error("Invalid response");
        emit updateStatusChanged();
    }
    reply->deleteLater();
}

void AutoUpdateManager::parseUpdateResponse(const QJsonObject &obj)
{
    m_latestVersion = obj.value("version").toString();
    m_releaseNotes = obj.value("release_notes").toString();
    
    if (isNewerVersion(m_latestVersion)) {
        m_status = UpdateAvailable;
        qDebug() << "AutoUpdate: New version available:" << m_latestVersion;
        emit updateReady(m_latestVersion);
    } else {
        m_status = Idle;
        qDebug() << "AutoUpdate: Already on latest version";
    }
    
    emit updateStatusChanged();
}

bool AutoUpdateManager::isNewerVersion(const QString &newVersion)
{
    QVersionNumber current = QVersionNumber::fromString(m_currentVersion);
    QVersionNumber latest = QVersionNumber::fromString(newVersion);
    return latest > current;
}

void AutoUpdateManager::downloadUpdate()
{
    m_status = Downloading;
    m_downloadProgress = 0.0;
    emit updateStatusChanged();
    emit downloadProgressChanged();
    
    qDebug() << "AutoUpdate: Downloading update...";
}

void AutoUpdateManager::onDownloadProgress(qint64 received, qint64 total)
{
    if (total > 0) {
        m_downloadProgress = static_cast<qreal>(received) / total;
        emit downloadProgressChanged();
    }
}

void AutoUpdateManager::onDownloadFinished()
{
    m_status = ReadyToInstall;
    emit updateStatusChanged();
    qDebug() << "AutoUpdate: Update ready to install";
}

void AutoUpdateManager::installUpdate()
{
    qDebug() << "AutoUpdate: Installing update (restart required)";
}

PrivacyManager::PrivacyManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
}

PrivacyManager* PrivacyManager::instance()
{
    if (!s_instance)
        s_instance = new PrivacyManager();
    return s_instance;
}

void PrivacyManager::loadSettings()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QFile file(path + "/privacy.json");
    
    if (file.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject()) {
            QJsonObject obj = doc.object();
            m_telemetry = obj.value("telemetry").toBool(false);
            m_dnt = obj.value("dnt").toBool(false);
            m_safeBrowsing = obj.value("safe_browsing").toBool(true);
            m_thirdPartyCookies = obj.value("third_party_cookies").toBool(true);
            m_retentionDays = obj.value("retention_days").toInt(30);
        }
        file.close();
    }
}

void PrivacyManager::saveSettings()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);
    QFile file(path + "/privacy.json");
    
    if (file.open(QIODevice::WriteOnly)) {
        QJsonObject obj;
        obj["telemetry"] = m_telemetry;
        obj["dnt"] = m_dnt;
        obj["safe_browsing"] = m_safeBrowsing;
        obj["third_party_cookies"] = m_thirdPartyCookies;
        obj["retention_days"] = m_retentionDays;
        file.write(QJsonDocument(obj).toJson());
        file.close();
    }
}

void PrivacyManager::setTelemetryEnabled(bool v)
{
    m_telemetry = v;
    saveSettings();
    emit settingsChanged();
}

void PrivacyManager::setDoNotTrack(bool v)
{
    m_dnt = v;
    saveSettings();
    emit settingsChanged();
}

void PrivacyManager::setSafeBrowsing(bool v)
{
    m_safeBrowsing = v;
    saveSettings();
    emit settingsChanged();
}

void PrivacyManager::setThirdPartyCookies(bool v)
{
    m_thirdPartyCookies = v;
    saveSettings();
    emit settingsChanged();
}

void PrivacyManager::setDataRetentionDays(int v)
{
    m_retentionDays = v;
    saveSettings();
    emit settingsChanged();
}

void PrivacyManager::clearBrowsingData()
{
    clearCookies();
    clearHistory();
    clearCache();
    emit dataCleared("browsing_data");
}

void PrivacyManager::clearCookies()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().remove(path + "/cookies.json");
    emit dataCleared("cookies");
}

void PrivacyManager::clearHistory()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().remove(path + "/history.json");
    emit dataCleared("history");
}

void PrivacyManager::clearCache()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir dir(path);
    dir.removeRecursively();
    emit dataCleared("cache");
}

void PrivacyManager::clearAll()
{
    clearBrowsingData();
    emit dataCleared("all");
}