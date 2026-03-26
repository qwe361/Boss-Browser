#pragma once

#include <QObject>
#include <QString>

class BrowserWindow : public QObject {
    Q_OBJECT
public:
    explicit BrowserWindow(QObject *parent = nullptr);
    Q_INVOKABLE void navigate(const QString &url);

signals:
    void urlChanged(const QString &url);

private:
    QString m_url;
};
