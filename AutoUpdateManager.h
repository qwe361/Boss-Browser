#pragma once

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QVersionNumber>

class AutoUpdateManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool autoCheckEnabled READ autoCheckEnabled WRITE setAutoCheckEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateStatusChanged)
    Q_PROPERTY(int updateStatus READ updateStatus NOTIFY updateStatusChanged)
    Q_PROPERTY(qreal downloadProgress READ downloadProgress NOTIFY downloadProgressChanged)
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY updateStatusChanged)

public:
    enum Status { Idle, Checking, UpdateAvailable, Downloading, ReadyToInstall, Error };
    Q_ENUM(Status)

    explicit AutoUpdateManager(QObject *parent = nullptr);
    static AutoUpdateManager* instance();

    bool autoCheckEnabled() const { return m_autoCheck; }
    void setAutoCheckEnabled(bool v) { m_autoCheck = v; emit settingsChanged(); }

    QString currentVersion() const { return m_currentVersion; }
    QString latestVersion() const { return m_latestVersion; }
    int updateStatus() const { return m_status; }
    qreal downloadProgress() const { return m_downloadProgress; }
    bool updateAvailable() const { return m_status == UpdateAvailable || m_status == ReadyToInstall; }

    void checkForUpdates();
    void downloadUpdate();
    void installUpdate();

signals:
    void settingsChanged();
    void updateStatusChanged();
    void downloadProgressChanged();
    void updateReady(const QString &version);
    void error(const QString &message);

private slots:
    void onReplyFinished();
    void onDownloadProgress(qint64 received, qint64 total);
    void onDownloadFinished();

private:
    static AutoUpdateManager* s_instance;
    QNetworkAccessManager *m_network = nullptr;
    bool m_autoCheck = true;
    QString m_currentVersion;
    QString m_latestVersion;
    QString m_updateUrl;
    QString m_releaseNotes;
    Status m_status = Idle;
    qreal m_downloadProgress = 0.0;
    QString m_downloadedFile;

    void parseUpdateResponse(const QJsonObject &obj);
    bool isNewerVersion(const QString &newVersion);
};

class PrivacyManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool telemetryEnabled READ telemetryEnabled WRITE setTelemetryEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool doNotTrack READ doNotTrack WRITE setDoNotTrack NOTIFY settingsChanged)
    Q_PROPERTY(bool safeBrowsing READ safeBrowsing WRITE setSafeBrowsing NOTIFY settingsChanged)
    Q_PROPERTY(bool thirdPartyCookies READ thirdPartyCookies WRITE setThirdPartyCookies NOTIFY settingsChanged)
    Q_PROPERTY(int dataRetentionDays READ dataRetentionDays WRITE setDataRetentionDays NOTIFY settingsChanged)

public:
    explicit PrivacyManager(QObject *parent = nullptr);
    static PrivacyManager* instance();

    bool telemetryEnabled() const { return m_telemetry; }
    void setTelemetryEnabled(bool v) { m_telemetry = v; emit settingsChanged(); }

    bool doNotTrack() const { return m_dnt; }
    void setDoNotTrack(bool v) { m_dnt = v; emit settingsChanged(); }

    bool safeBrowsing() const { return m_safeBrowsing; }
    void setSafeBrowsing(bool v) { m_safeBrowsing = v; emit settingsChanged(); }

    bool thirdPartyCookies() const { return m_thirdPartyCookies; }
    void setThirdPartyCookies(bool v) { m_thirdPartyCookies = v; emit settingsChanged(); }

    int dataRetentionDays() const { return m_retentionDays; }
    void setDataRetentionDays(int v) { m_retentionDays = v; emit settingsChanged(); }

    void clearBrowsingData();
    void clearCookies();
    void clearHistory();
    void clearCache();
    void clearAll();

    QString privacyPolicyUrl() const { return "https://sleekbrowser.example.com/privacy"; }
    QString telemetryPolicyUrl() const { return "https://sleekbrowser.example.com/telemetry"; }

signals:
    void settingsChanged();
    void dataCleared(const QString &dataType);

private:
    static PrivacyManager* s_instance;
    bool m_telemetry = false;
    bool m_dnt = false;
    bool m_safeBrowsing = true;
    bool m_thirdPartyCookies = true;
    int m_retentionDays = 30;

    void loadSettings();
    void saveSettings();
};