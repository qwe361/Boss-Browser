#include "AdvancedManagers.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>

SessionManager* SessionManager::s_instance = nullptr;
SpellCheckManager* SpellCheckManager::s_instance = nullptr;
DomainSecurityManager* DomainSecurityManager::s_instance = nullptr;
BrowserContextManager* BrowserContextManager::s_instance = nullptr;

SessionManager* SessionManager::instance() { if (!s_instance) s_instance = new SessionManager(); return s_instance; }
SessionManager::SessionManager(QObject *parent) : QObject(parent) { QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); QDir().mkpath(d); m_storagePath = d + "/sessions.json"; load(); if (m_sessions.isEmpty()) { m_sessions.append(QVariantMap({{"id", 1}, {"name", "Default"}, {"tabs", QVariantList()}})); m_activeSessionId = 1; } }
void SessionManager::load() { QFile f(m_storagePath); if (!f.open(QIODevice::ReadOnly)) return; QJsonDocument d = QJsonDocument::fromJson(f.readAll()); f.close(); if (d.isObject()) { QJsonObject o = d.object(); m_activeSessionId = o.value("active").toInt(1); QJsonArray arr = o.value("sessions").toArray(); for (auto v : arr) m_sessions.append(v.toObject().toVariantMap()); } }
void SessionManager::save() { QFile f(m_storagePath); if (!f.open(QIODevice::WriteOnly)) return; QJsonObject o; o["active"] = m_activeSessionId; o["sessions"] = QJsonArray::fromVariantList(m_sessions); f.write(QJsonDocument(o).toJson()); f.close(); }
int SessionManager::createSession(const QString &name) { int id = m_sessions.isEmpty() ? 1 : m_sessions.last().toMap().value("id").toInt() + 1; m_sessions.append(QVariantMap({{"id", id}, {"name", name}, {"tabs", QVariantList()}})); save(); emit sessionsChanged(); return id; }
void SessionManager::deleteSession(int id) { for (int i = 0; i < m_sessions.size(); ++i) if (m_sessions[i].toMap().value("id").toInt() == id) { m_sessions.removeAt(i); if (m_activeSessionId == id) m_activeSessionId = m_sessions.isEmpty() ? -1 : m_sessions[0].toMap().value("id").toInt(); save(); emit sessionsChanged(); return; } }
void SessionManager::renameSession(int id, const QString &name) { for (int i = 0; i < m_sessions.size(); ++i) if (m_sessions[i].toMap().value("id").toInt() == id) { m_sessions[i] = QVariantMap({{"id", id}, {"name", name}, {"tabs", m_sessions[i].toMap().value("tabs")}}); save(); emit sessionsChanged(); return; } }
void SessionManager::setActiveSession(int id) { m_activeSessionId = id; save(); emit activeSessionChanged(); }
int SessionManager::findSession(int id) { for (int i = 0; i < m_sessions.size(); ++i) if (m_sessions[i].toMap().value("id").toInt() == id) return i; return -1; }
void SessionManager::addTabToSession(int sessionId, const QString &url, const QString &title) { int idx = findSession(sessionId); if (idx >= 0) { QVariantList tabs = m_sessions[idx].toMap().value("tabs").toList(); tabs.append(QVariantMap({{"url", url}, {"title", title}})); m_sessions[idx]["tabs"] = tabs; save(); } }
void SessionManager::removeTabFromSession(int sessionId, int tabIndex) { int idx = findSession(sessionId); if (idx >= 0) { QVariantList tabs = m_sessions[idx].toMap().value("tabs").toList(); if (tabIndex >= 0 && tabIndex < tabs.size()) { tabs.removeAt(tabIndex); m_sessions[idx]["tabs"] = tabs; save(); } } }
QVariantList SessionManager::getSessionTabs(int sessionId) { int idx = findSession(sessionId); return idx >= 0 ? m_sessions[idx].toMap().value("tabs").toList() : QVariantList(); }
int SessionManager::saveCurrentSession() { return m_activeSessionId; }
void SessionManager::restoreSession(int sessionId) { setActiveSession(sessionId); emit sessionRestored(sessionId); }
void SessionManager::closeActiveSession() { if (m_activeSessionId > 0) deleteSession(m_activeSessionId); }
void SessionManager::autoSaveCurrentSession() { save(); }

SpellCheckManager* SpellCheckManager::instance() { if (!s_instance) s_instance = new SpellCheckManager(); return s_instance; }
SpellCheckManager::SpellCheckManager(QObject *parent) : QObject(parent) { QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); QDir().mkpath(d); m_storagePath = d + "/spellcheck.json"; load(); }
void SpellCheckManager::load() { QFile f(m_storagePath); if (!f.open(QIODevice::ReadOnly)) return; QJsonDocument d = QJsonDocument::fromJson(f.readAll()); f.close(); if (d.isObject()) { QJsonObject o = d.object(); m_enabled = o.value("enabled").toBool(true); for (auto v : o.value("languages").toArray()) m_languages.append(v.toString()); } if (m_languages.isEmpty()) m_languages << "en-US"; }
void SpellCheckManager::save() { QFile f(m_storagePath); if (!f.open(QIODevice::WriteOnly)) return; QJsonObject o; o["enabled"] = m_enabled; o["languages"] = QJsonArray::fromStringList(m_languages); f.write(QJsonDocument(o).toJson()); f.close(); }
void SpellCheckManager::addLanguage(const QString &lang) { if (!m_languages.contains(lang)) { m_languages.append(lang); save(); emit languagesChanged(); } }
void SpellCheckManager::removeLanguage(const QString &lang) { m_languages.removeAll(lang); save(); emit languagesChanged(); }
void SpellCheckManager::setLanguages(const QStringList &langs) { m_languages = langs; save(); emit languagesChanged(); }
QStringList SpellCheckManager::getSuggestions(const QString &word, const QString &lang) { Q_UNUSED(word); Q_UNUSED(lang); return QStringList(); }

DomainSecurityManager* DomainSecurityManager::instance() { if (!s_instance) s_instance = new DomainSecurityManager(); return s_instance; }
DomainSecurityManager::DomainSecurityManager(QObject *parent) : QObject(parent) { QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); QDir().mkpath(d); m_cachePath = d + "/security_cache.json"; load(); }
void DomainSecurityManager::load() { QFile f(m_cachePath); if (!f.open(QIODevice::ReadOnly)) return; QJsonDocument d = QJsonDocument::fromJson(f.readAll()); f.close(); if (d.isObject()) { QJsonObject o = d.object(); m_safeBrowsing = o.value("safe_browsing").toBool(true); for (auto it = o.value("cache").toObject().begin(); it != o.value("cache").toObject().end(); ++it) m_cache[it.key()] = it.value().toInt(); } }
void DomainSecurityManager::save() { QFile f(m_cachePath); if (!f.open(QIODevice::WriteOnly)) return; QJsonObject o; o["safe_browsing"] = m_safeBrowsing; QJsonObject c; for (auto it = m_cache.begin(); it != m_cache.end(); ++it) c[it.key()] = it.value(); o["cache"] = c; f.write(QJsonDocument(o).toJson()); f.close(); }
int DomainSecurityManager::checkDomain(const QString &domain) { if (m_cache.contains(domain)) return m_cache[domain]; int result = querySafeBrowsingAPI(domain); m_cache[domain] = result; m_recentChecks.prepend(QVariantMap({{"domain", domain}, {"result", result}, {"time", QDateTime::currentSecsSinceEpoch()}})); if (m_recentChecks.size() > 50) m_recentChecks.removeLast(); save(); emit securityCheckCompleted(domain, result); return result; }
int DomainSecurityManager::querySafeBrowsingAPI(const QString &domain) { Q_UNUSED(domain); return Unknown; }
void DomainSecurityManager::reportPhishing(const QString &domain) { m_cache[domain] = Dangerous; save(); }
void DomainSecurityManager::reportMalware(const QString &domain) { m_cache[domain] = Dangerous; save(); }
QVariantList DomainSecurityManager::getRecentChecks() { return m_recentChecks; }

BrowserContextManager* BrowserContextManager::instance() { if (!s_instance) s_instance = new BrowserContextManager(); return s_instance; }
BrowserContextManager::BrowserContextManager(QObject *parent) : QObject(parent) { QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); QDir().mkpath(d); m_profilesPath = d + "/profiles.json"; load(); if (m_profiles.isEmpty()) { m_profiles.append(QVariantMap({{"id", 0}, {"name", "Default"}, {"path", d + "/Default"}})); m_activeProfileId = 0; } }
void BrowserContextManager::load() { QFile f(m_profilesPath); if (!f.open(QIODevice::ReadOnly)) return; QJsonDocument d = QJsonDocument::fromJson(f.readAll()); f.close(); if (d.isObject()) { QJsonObject o = d.object(); m_activeProfileId = o.value("active").toInt(0); QJsonArray arr = o.value("profiles").toArray(); for (auto v : arr) m_profiles.append(v.toObject().toVariantMap()); } }
void BrowserContextManager::save() { QFile f(m_profilesPath); if (!f.open(QIODevice::WriteOnly)) return; QJsonObject o; o["active"] = m_activeProfileId; o["profiles"] = QJsonArray::fromVariantList(m_profiles); f.write(QJsonDocument(o).toJson()); f.close(); }
int BrowserContextManager::createProfile(const QString &name, const QString &avatar) { int id = m_profiles.isEmpty() ? 0 : m_profiles.last().toMap().value("id").toInt() + 1; QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/" + QString::number(id); QDir().mkpath(path); m_profiles.append(QVariantMap({{"id", id}, {"name", name}, {"avatar", avatar}, {"path", path}})); save(); emit profilesChanged(); return id; }
void BrowserContextManager::deleteProfile(int id) { for (int i = 0; i < m_profiles.size(); ++i) if (m_profiles[i].toMap().value("id").toInt() == id) { QDir().remove(m_profiles[i].toMap().value("path").toString()); m_profiles.removeAt(i); if (m_activeProfileId == id) m_activeProfileId = 0; save(); emit profilesChanged(); return; } }
void BrowserContextManager::renameProfile(int id, const QString &name) { for (int i = 0; i < m_profiles.size(); ++i) if (m_profiles[i].toMap().value("id").toInt() == id) { m_profiles[i]["name"] = name; save(); emit profilesChanged(); return; } }
void BrowserContextManager::setActiveProfile(int id) { m_activeProfileId = id; for (const QVariant &p : m_profiles) if (p.toMap().value("id").toInt() == id) m_activeDataPath = p.toMap().value("path").toString(); save(); emit activeProfileChanged(); }
int BrowserContextManager::findProfile(int id) { for (int i = 0; i < m_profiles.size(); ++i) if (m_profiles[i].toMap().value("id").toInt() == id) return i; return -1; }
QString BrowserContextManager::getProfilePath(int id) { int idx = findProfile(id); return idx >= 0 ? m_profiles[idx].toMap().value("path").toString() : QString(); }
QString BrowserContextManager::getProfileDataPath(int id) { return getProfilePath(id); }
void BrowserContextManager::importProfile(const QString &importPath, const QString &profileName) { Q_UNUSED(importPath); createProfile(profileName); }
void BrowserContextManager::exportProfile(int id, const QString &exportPath) { Q_UNUSED(id); Q_UNUSED(exportPath); }
void BrowserContextManager::setActiveProfileDataPath(const QString &path) { m_activeDataPath = path; }