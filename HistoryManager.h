#pragma once

#include <QObject>
#include <QVariantList>
#include <QString>
#include <QDateTime>

class HistoryManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
public:
    explicit HistoryManager(QObject *parent = nullptr);
    static HistoryManager* instance();

    Q_INVOKABLE void addHistory(const QString &url, const QString &title);
    Q_INVOKABLE void removeHistory(int index);
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE QVariantList searchHistory(const QString &query);

    QVariantList history() const { return m_history; }

    void loadFromStorage();
    void saveToStorage();

signals:
    void historyChanged();

private:
    static HistoryManager* s_instance;
    QVariantList m_history;
    QString m_storagePath;

    void trimOldEntries(int maxEntries = 1000);
};

class BookmarkManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList bookmarks READ bookmarks NOTIFY bookmarksChanged)
public:
    explicit BookmarkManager(QObject *parent = nullptr);
    static BookmarkManager* instance();

    Q_INVOKABLE bool addBookmark(const QString &url, const QString &title, const QString &folder = "default");
    Q_INVOKABLE bool removeBookmark(const QString &url);
    Q_INVOKABLE bool isBookmarked(const QString &url);
    Q_INVOKABLE void moveBookmark(int fromIndex, int toIndex);
    Q_INVOKABLE QVariantList getBookmarksByFolder(const QString &folder);

    QVariantList bookmarks() const { return m_bookmarks; }
    Q_INVOKABLE QVariantList folders() const;

    void loadFromStorage();
    void saveToStorage();

signals:
    void bookmarksChanged();

private:
    static BookmarkManager* s_instance;
    QVariantList m_bookmarks;
    QString m_storagePath;
    QStringList m_folderList;
};