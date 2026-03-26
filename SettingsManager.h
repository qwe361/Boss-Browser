#pragma once

#include <QObject>
#include <QVariantList>
#include <QString>
#include <QStringList>
#include <QFileInfo>
#include <QDir>

#if defined(HAVE_CEF)
#include <include/cef_download_handler.h>
#include <include/cef_browser.h>
#endif

class DownloadItem : public QObject {
    Q_OBJECT
    Q_PROPERTY(int id READ id CONSTANT)
    Q_PROPERTY(QString url READ url CONSTANT)
    Q_PROPERTY(QString filename READ filename CONSTANT)
    Q_PROPERTY(QString mimeType READ mimeType CONSTANT)
    Q_PROPERTY(qint64 totalBytes READ totalBytes CONSTANT)
    Q_PROPERTY(qint64 receivedBytes READ receivedBytes NOTIFY progressChanged)
    Q_PROPERTY(int percent READ percent NOTIFY progressChanged)
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)

public:
    enum State { InProgress, Completed, Canceled, Failed };
    Q_ENUM(State)

    int id() const { return m_id; }
    QString url() const { return m_url; }
    QString filename() const { return m_filename; }
    QString mimeType() const { return m_mimeType; }
    qint64 totalBytes() const { return m_totalBytes; }
    qint64 receivedBytes() const { return m_receivedBytes; }
    int percent() const { 
        return m_totalBytes > 0 ? int((m_receivedBytes * 100) / m_totalBytes) : 0; 
    }
    QString state() const { 
        switch (m_state) {
            case InProgress: return "in_progress";
            case Completed: return "completed";
            case Canceled: return "canceled";
            case Failed: return "failed";
            default: return "unknown";
        }
    }

    void setProgress(qint64 received, qint64 total) {
        m_receivedBytes = received;
        m_totalBytes = total;
        emit progressChanged();
    }
    void setState(State s) {
        m_state = s;
        emit stateChanged();
    }

private:
    int m_id;
    QString m_url;
    QString m_filename;
    QString m_mimeType;
    qint64 m_totalBytes = 0;
    qint64 m_receivedBytes = 0;
    State m_state = InProgress;

    friend class DownloadManager;
    DownloadItem(int id, const QString &url, const QString &filename, 
                 const QString &mimeType, qint64 totalBytes, QObject *parent = nullptr)
        : QObject(parent), m_id(id), m_url(url), m_filename(filename),
          m_mimeType(mimeType), m_totalBytes(totalBytes) {}
};

class DownloadManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList downloads READ downloads NOTIFY downloadsChanged)
    Q_PROPERTY(QString downloadPath READ downloadPath WRITE setDownloadPath)
public:
    explicit DownloadManager(QObject *parent = nullptr);
    static DownloadManager* instance();

    QVariantList downloads() const { return m_downloads; }
    QString downloadPath() const { return m_downloadPath; }
    void setDownloadPath(const QString &path) { m_downloadPath = path; }

    Q_INVOKABLE void cancelDownload(int id);
    Q_INVOKABLE void pauseDownload(int id);
    Q_INVOKABLE void resumeDownload(int id);
    Q_INVOKABLE void removeDownload(int id);
    Q_INVOKABLE void openDownload(int id);
    Q_INVOKABLE void showInFolder(int id);

    void startDownload(const QString &url, const QString &filename,
                       const QString &mimeType, qint64 totalBytes);

signals:
    void downloadsChanged();
    void downloadStarted(int id, const QString &filename);
    void downloadCompleted(int id, const QString &path);
    void downloadFailed(int id, const QString &error);
    void progressChanged(int id, int percent);

private:
    static DownloadManager* s_instance;
    QList<DownloadItem*> m_downloads;
    QString m_downloadPath;
    int m_nextId = 1;
};

class SettingsManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool javascriptEnabled READ javascriptEnabled WRITE setJavascriptEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool imagesEnabled READ imagesEnabled WRITE setImagesEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool cookiesEnabled READ cookiesEnabled WRITE setCookiesEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool localStorageEnabled READ localStorageEnabled WRITE setLocalStorageEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool doNotTrack READ doNotTrack WRITE setDoNotTrack NOTIFY settingsChanged)
    Q_PROPERTY(int defaultZoom READ defaultZoom WRITE setDefaultZoom NOTIFY settingsChanged)
    Q_PROPERTY(QString defaultSearchEngine READ defaultSearchEngine WRITE setDefaultSearchEngine NOTIFY settingsChanged)
    Q_PROPERTY(bool safeBrowsingEnabled READ safeBrowsingEnabled WRITE setSafeBrowsingEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool hardwareAcceleration READ hardwareAcceleration WRITE setHardwareAcceleration NOTIFY settingsChanged)
    Q_PROPERTY(bool pinchEnabled READ pinchEnabled WRITE setPinchEnabled NOTIFY settingsChanged)

public:
    explicit SettingsManager(QObject *parent = nullptr);
    static SettingsManager* instance();

    bool javascriptEnabled() const { return m_javascriptEnabled; }
    void setJavascriptEnabled(bool v) { m_javascriptEnabled = v; emit settingsChanged(); }

    bool imagesEnabled() const { return m_imagesEnabled; }
    void setImagesEnabled(bool v) { m_imagesEnabled = v; emit settingsChanged(); }

    bool cookiesEnabled() const { return m_cookiesEnabled; }
    void setCookiesEnabled(bool v) { m_cookiesEnabled = v; emit settingsChanged(); }

    bool localStorageEnabled() const { return m_localStorageEnabled; }
    void setLocalStorageEnabled(bool v) { m_localStorageEnabled = v; emit settingsChanged(); }

    bool doNotTrack() const { return m_doNotTrack; }
    void setDoNotTrack(bool v) { m_doNotTrack = v; emit settingsChanged(); }

    int defaultZoom() const { return m_defaultZoom; }
    void setDefaultZoom(int v) { m_defaultZoom = v; emit settingsChanged(); }

    QString defaultSearchEngine() const { return m_defaultSearchEngine; }
    void setDefaultSearchEngine(const QString &v) { m_defaultSearchEngine = v; emit settingsChanged(); }

    bool safeBrowsingEnabled() const { return m_safeBrowsingEnabled; }
    void setSafeBrowsingEnabled(bool v) { m_safeBrowsingEnabled = v; emit settingsChanged(); }

    bool hardwareAcceleration() const { return m_hardwareAcceleration; }
    void setHardwareAcceleration(bool v) { m_hardwareAcceleration = v; emit settingsChanged(); }

    bool pinchEnabled() const { return m_pinchEnabled; }
    void setPinchEnabled(bool v) { m_pinchEnabled = v; emit settingsChanged(); }

    void load();
    void save();

signals:
    void settingsChanged();

private:
    static SettingsManager* s_instance;
    bool m_javascriptEnabled = true;
    bool m_imagesEnabled = true;
    bool m_cookiesEnabled = true;
    bool m_localStorageEnabled = true;
    bool m_doNotTrack = false;
    int m_defaultZoom = 100;
    QString m_defaultSearchEngine = "duckduckgo";
    bool m_safeBrowsingEnabled = true;
    bool m_hardwareAcceleration = true;
    bool m_pinchEnabled = true;
    QString m_settingsPath;
};