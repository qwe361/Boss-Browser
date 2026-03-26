#include "CrashReporter.h"
#include <QCoreApplication>
#include <QDebug>
#include <QStandardPaths>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <csignal>

#if defined(Q_OS_MAC)
#include <sys/syslimits.h>
#include <mach/mach.h>
#endif

CrashReporter* CrashReporter::s_instance = nullptr;
Logger* Logger::s_instance = nullptr;

CrashReporter* CrashReporter::instance()
{
    if (!s_instance)
        s_instance = new CrashReporter();
    return s_instance;
}

CrashReporter::CrashReporter(QObject *parent)
    : QObject(parent)
{
    m_appName = "SleekBrowser";
    m_appVersion = "1.0.0";
    
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_crashPath = dataDir + "/crashes";
    QDir().mkpath(m_crashPath);
}

void CrashReporter::initialize()
{
    setupGlobalHandlers();
    qDebug() << "CrashReporter initialized. Crash path:" << m_crashPath;
}

void CrashReporter::setupGlobalHandlers()
{
#if defined(Q_OS_UNIX) && !defined(Q_OS_MAC)
    std::signal(SIGSEGV, [](int sig) {
        CrashReporter::instance()->reportCrash("SIGSEGV", QString("Signal %1").arg(sig));
        _Exit(1);
    });
    std::signal(SIGABRT, [](int sig) {
        CrashReporter::instance()->reportCrash("SIGABRT", QString("Signal %1").arg(sig));
        _Exit(1);
    });
#endif
}

void CrashReporter::reportCrash(const QString &message, const QString &stackTrace)
{
    if (!m_enabled)
        return;

    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd_hh-mm-ss");
    QString reportFile = QString("%1/%2_%3.json").arg(m_crashPath, m_appName, timestamp);
    
    QJsonObject report;
    report["app_name"] = m_appName;
    report["app_version"] = m_appVersion;
    report["timestamp"] = timestamp;
    report["message"] = message;
    report["stack_trace"] = stackTrace;
    report["platform"] = QSysInfo::productType();
    report["os_version"] = QSysInfo::productVersion();

    QFile file(reportFile);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(report).toJson());
        file.close();
        emit crashReportCreated(reportFile);
        qWarning() << "Crash report saved:" << reportFile;
    }
}

void CrashReporter::reportAssertion(const QString &file, int line, const QString &condition)
{
    QString msg = QString("Assertion failed at %1:%2: %3").arg(file).arg(line).arg(condition);
    reportCrash("Assertion", msg);
}

QStringList CrashReporter::getRecentCrashReports()
{
    QDir dir(m_crashPath);
    QStringList filters;
    filters << "*.json";
    QFileInfoList files = dir.entryInfoList(filters, QDir::Files, QDir::Time);
    
    QStringList result;
    for (const QFileInfo &fi : files) {
        result.append(fi.filePath());
    }
    return result;
}

bool CrashReporter::uploadCrashReport(const QString &reportPath)
{
    if (m_uploadEndpoint.isEmpty())
        return false;

    QFile file(reportPath);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QByteArray data = file.readAll();
    file.close();

    QNetworkAccessManager mgr;
    QNetworkRequest request;
    request.setUrl(QUrl(m_uploadEndpoint));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QNetworkReply *reply = mgr.post(request, data);
    
    QObject::connect(reply, &QNetworkReply::finished, [reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "Failed to upload crash report:" << reply->errorString();
        } else {
            qDebug() << "Crash report uploaded successfully";
        }
        reply->deleteLater();
    });
    
    return true;
}

Logger::Logger(QObject *parent)
    : QObject(parent)
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_logPath = dataDir + "/logs";
    QDir().mkpath(m_logPath);
    
    m_logFile = m_logPath + "/sleekbrowser.log";
    m_file = new QFile(m_logFile, this);
    
    if (m_file->open(QIODevice::WriteOnly | QIODevice::Append)) {
        qDebug() << "Logger initialized. Log file:" << m_logFile;
    }
}

Logger* Logger::instance()
{
    if (!s_instance)
        s_instance = new Logger();
    return s_instance;
}

void Logger::setLogFile(const QString &path)
{
    if (m_file && m_file->isOpen()) {
        m_file->close();
    }
    m_logFile = path;
    m_file->setFileName(path);
    m_file->open(QIODevice::WriteOnly | QIODevice::Append);
}

void Logger::setMaxFileSize(qint64 size)
{
    m_maxFileSize = size;
    rotateLogs();
}

void Logger::setMaxFiles(int count)
{
    m_maxFiles = count;
}

void Logger::rotateLogs()
{
    if (!m_file || !m_file->size() < m_maxFileSize)
        return;

    m_file->close();
    
    for (int i = m_maxFiles - 1; i >= 1; --i) {
        QString oldFile = QString("%1.%2").arg(m_logFile).arg(i);
        QString newFile = QString("%1.%2").arg(m_logFile).arg(i + 1);
        QFile::remove(newFile);
        QFile::rename(oldFile, newFile);
    }
    
    QString backupFile = QString("%1.1").arg(m_logFile);
    QFile::rename(m_logFile, backupFile);
    
    m_file->open(QIODevice::WriteOnly | QIODevice::Append);
}

void Logger::writeToFile(const QString &msg)
{
    if (m_file && m_file->isOpen()) {
        m_file->write(msg.toUtf8());
        m_file->write("\n");
        m_file->flush();
    }
}

QString Logger::levelString(int level)
{
    switch (level) {
        case Debug: return "DEBUG";
        case Info: return "INFO";
        case Warning: return "WARN";
        case Error: return "ERROR";
        case Critical: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

void Logger::log(int level, const QString &tag, const QString &msg)
{
    if (level < m_level)
        return;

    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    QString line = QString("[%1] [%2] [%3] %4").arg(timestamp, levelString(level), tag, msg);
    
    writeToFile(line);
    emit messageLogged(level, tag, msg, QDateTime::currentSecsSinceEpoch());
}

void Logger::debug(const QString &msg) { log(Debug, "App", msg); }
void Logger::info(const QString &msg) { log(Info, "App", msg); }
void Logger::warning(const QString &msg) { log(Warning, "App", msg); }
void Logger::error(const QString &msg) { log(Error, "App", msg); }
void Logger::critical(const QString &msg) { log(Critical, "App", msg); }

QStringList Logger::getRecentLogs(int lines)
{
    if (!m_file->exists())
        return QStringList();

    QFile file(m_logFile);
    if (!file.open(QIODevice::ReadOnly))
        return QStringList();

    QList<QByteArray> allLines = file.readAll().split('\n');
    file.close();

    int start = qMax(0, allLines.size() - lines);
    QStringList result;
    for (int i = start; i < allLines.size(); ++i) {
        result.append(QString::fromUtf8(allLines[i]));
    }
    return result;
}

void Logger::clearLogs()
{
    if (m_file && m_file->isOpen()) {
        m_file->close();
    }
    QFile::remove(m_logFile);
    for (int i = 1; i <= m_maxFiles; ++i) {
        QString oldFile = QString("%1.%2").arg(m_logFile).arg(i);
        QFile::remove(oldFile);
    }
    m_file->open(QIODevice::WriteOnly | QIODevice::Append);
}