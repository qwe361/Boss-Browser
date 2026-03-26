#include "HistoryManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDir>
#include <QDebug>

HistoryManager* HistoryManager::s_instance = nullptr;
BookmarkManager* BookmarkManager::s_instance = nullptr;

HistoryManager::HistoryManager(QObject *parent)
    : QObject(parent)
{
    QString dataDir = QDir::homePath() + "/.sleekbrowser";
    QDir().mkpath(dataDir);
    m_storagePath = dataDir + "/history.json";
    loadFromStorage();
}

HistoryManager* HistoryManager::instance()
{
    if (!s_instance)
        s_instance = new HistoryManager();
    return s_instance;
}

void HistoryManager::loadFromStorage()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isArray())
        return;

    m_history = doc.array().toVariantList();
}

void HistoryManager::saveToStorage()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly))
        return;

    QJsonArray arr = QJsonArray::fromVariantList(m_history);
    file.write(QJsonDocument(arr).toJson());
    file.close();
}

void HistoryManager::addHistory(const QString &url, const QString &title)
{
    if (url.isEmpty() || url == "about:blank")
        return;

    QVariantMap entry;
    entry["url"] = url;
    entry["title"] = title.isEmpty() ? url : title;
    entry["timestamp"] = QDateTime::currentSecsSinceEpoch();

    m_history.prepend(QVariant::fromValue(entry));
    trimOldEntries();
    saveToStorage();
    emit historyChanged();
}

void HistoryManager::removeHistory(int index)
{
    if (index >= 0 && index < m_history.size()) {
        m_history.removeAt(index);
        saveToStorage();
        emit historyChanged();
    }
}

void HistoryManager::clearHistory()
{
    m_history.clear();
    saveToStorage();
    emit historyChanged();
}

QVariantList HistoryManager::searchHistory(const QString &query)
{
    if (query.isEmpty())
        return m_history;

    QVariantList results;
    QString lowerQuery = query.toLower();

    for (const QVariant &item : m_history) {
        QVariantMap entry = item.toMap();
        QString title = entry.value("title").toString().toLower();
        QString url = entry.value("url").toString().toLower();

        if (title.contains(lowerQuery) || url.contains(lowerQuery)) {
            results.append(item);
        }
    }
    return results;
}

void HistoryManager::trimOldEntries(int maxEntries)
{
    while (m_history.size() > maxEntries) {
        m_history.removeLast();
    }
}

BookmarkManager::BookmarkManager(QObject *parent)
    : QObject(parent)
{
    QString dataDir = QDir::homePath() + "/.sleekbrowser";
    QDir().mkpath(dataDir);
    m_storagePath = dataDir + "/bookmarks.json";
    m_folderList << "default" << "mobile" << "work";
    loadFromStorage();
}

BookmarkManager* BookmarkManager::instance()
{
    if (!s_instance)
        s_instance = new BookmarkManager();
    return s_instance;
}

void BookmarkManager::loadFromStorage()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isArray())
        return;

    m_bookmarks = doc.array().toVariantList();
}

void BookmarkManager::saveToStorage()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly))
        return;

    QJsonArray arr = QJsonArray::fromVariantList(m_bookmarks);
    file.write(QJsonDocument(arr).toJson());
    file.close();
}

bool BookmarkManager::addBookmark(const QString &url, const QString &title, const QString &folder)
{
    if (url.isEmpty() || isBookmarked(url))
        return false;

    QVariantMap entry;
    entry["url"] = url;
    entry["title"] = title.isEmpty() ? url : title;
    entry["folder"] = folder.isEmpty() ? "default" : folder;
    entry["created"] = QDateTime::currentSecsSinceEpoch();

    m_bookmarks.append(QVariant::fromValue(entry));
    saveToStorage();
    emit bookmarksChanged();
    return true;
}

bool BookmarkManager::removeBookmark(const QString &url)
{
    for (int i = 0; i < m_bookmarks.size(); ++i) {
        if (m_bookmarks[i].toMap().value("url").toString() == url) {
            m_bookmarks.removeAt(i);
            saveToStorage();
            emit bookmarksChanged();
            return true;
        }
    }
    return false;
}

bool BookmarkManager::isBookmarked(const QString &url)
{
    for (const QVariant &item : m_bookmarks) {
        if (item.toMap().value("url").toString() == url)
            return true;
    }
    return false;
}

void BookmarkManager::moveBookmark(int fromIndex, int toIndex)
{
    if (fromIndex < 0 || fromIndex >= m_bookmarks.size())
        return;
    if (toIndex < 0 || toIndex >= m_bookmarks.size())
        return;

    m_bookmarks.move(fromIndex, toIndex);
    saveToStorage();
    emit bookmarksChanged();
}

QVariantList BookmarkManager::getBookmarksByFolder(const QString &folder)
{
    QVariantList results;
    for (const QVariant &item : m_bookmarks) {
        QVariantMap entry = item.toMap();
        if (entry.value("folder").toString() == folder) {
            results.append(item);
        }
    }
    return results;
}

QVariantList BookmarkManager::folders() const
{
    QVariantList result;
    for (const QString &folder : m_folderList) {
        result.append(folder);
    }
    return result;
}