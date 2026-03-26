#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>

class CrashReporter : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool crashReportingEnabled READ crashReportingEnabled WRITE setCrashReportingEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString crashReportPath READ crashReportPath CONSTANT)
public:
    explicit CrashReporter(QObject *parent = nullptr);
    static CrashReporter* instance();

    bool crashReportingEnabled() const { return m_enabled; }
    void setCrashReportingEnabled(bool v) { m_enabled = v; emit settingsChanged(); }
    QString crashReportPath() const { return m_crashPath; }

    void initialize();
    void reportCrash(const QString &message, const QString &stackTrace = QString());
    void reportAssertion(const QString &file, int line, const QString &condition);

    QStringList getRecentCrashReports();
    bool uploadCrashReport(const QString &reportPath);

    void setUploadEndpoint(const QString &url) { m_uploadEndpoint = url; }

signals:
    void settingsChanged();
    void crashReportCreated(const QString &reportPath);

private:
    static CrashReporter* s_instance;
    bool m_enabled = true;
    QString m_crashPath;
    QString m_uploadEndpoint;
    QString m_appVersion;
    QString m_appName;

    void writeMinidump(const QString &reportPath);
    void setupGlobalHandlers();
};

class Logger : public QObject {
    Q_OBJECT
    Q_PROPERTY(int logLevel READ logLevel WRITE setLogLevel NOTIFY logLevelChanged)
public:
    enum Level { Debug = 0, Info = 1, Warning = 2, Error = 3, Critical = 4 };
    Q_ENUM(Level)

    explicit Logger(QObject *parent = nullptr);
    static Logger* instance();

    int logLevel() const { return m_level; }
    void setLogLevel(int v) { m_level = v; emit logLevelChanged(); }

    void debug(const QString &msg);
    void info(const QString &msg);
    void warning(const QString &msg);
    void error(const QString &msg);
    void critical(const QString &msg);

    void log(int level, const QString &tag, const QString &msg);

    void setLogFile(const QString &path);
    void setMaxFileSize(qint64 size);
    void setMaxFiles(int count);

    QStringList getRecentLogs(int lines = 100);
    void clearLogs();

signals:
    void logLevelChanged();
    void messageLogged(int level, const QString &tag, const QString &message, qint64 timestamp);

private:
    static Logger* s_instance;
    int m_level = Debug;
    QString m_logPath;
    QString m_logFile;
    qint64 m_maxFileSize = 10 * 1024 * 1024;
    int m_maxFiles = 3;
    QFile *m_file = nullptr;

    void rotateLogs();
    void writeToFile(const QString &msg);
    QString levelString(int level);
};