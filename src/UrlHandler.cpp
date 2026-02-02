#include "UrlHandler.h"
#include "mudlet.h"
#include "TGameDetails.h"
#include "enums.h"
#include "HostManager.h"
#include "Host.h"
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>

UrlHandler::ConnectionInfo UrlHandler::parseUrl(const QUrl& url)
{
    ConnectionInfo info;
    info.scheme = url.scheme().toLower();
    
    if (info.scheme != "telnet" && info.scheme != "mudlet") {
        return info;
    }

    info.host = url.host();
    if (info.host.isEmpty()) {
        return info;
    }

    info.port = url.port(23);
    info.username = url.userName();
    info.password = url.password();
    info.valid = true;

    return info;
}

QString UrlHandler::findMatchingProfile(const ConnectionInfo& info)
{
    QStringList profileNames;
    
    // 1. Check existing user profiles
    QDir profilesDir(mudlet::getMudletPath(enums::profilesPath));
    profileNames = profilesDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    
    // 2. Add predefined game profiles
    profileNames += TGameDetails::keys();
    profileNames.removeDuplicates();

    QString bestMatch;
    QDateTime latestTime;

    for (const QString& name : profileNames) {
        QString profileHost = mudlet::readProfileData(name, "url");
        QString profilePortStr = mudlet::readProfileData(name, "port");
        int profilePort = profilePortStr.isEmpty() ? 23 : profilePortStr.toInt();

        // Check for match (case-insensitive host)
        if (profileHost.compare(info.host, Qt::CaseInsensitive) == 0 && profilePort == info.port) {
            // If multiple matches, take the most recently modified one
            QString profilePath = mudlet::getMudletPath(enums::profileHomePath, name);
            QFileInfo fi(profilePath);
            QDateTime modTime = fi.lastModified();

            if (bestMatch.isEmpty() || modTime > latestTime) {
                bestMatch = name;
                latestTime = modTime;
            }
        }
    }

    return bestMatch;
}

QString UrlHandler::createProfile(const ConnectionInfo& info)
{
    if (!info.valid) return QString();

    // Generate clean name from hostname
    QString profileName = info.host;
    int dotIndex = profileName.indexOf('.');
    if (dotIndex > 0) {
        profileName = profileName.left(dotIndex);
    }
    
    if (!profileName.isEmpty()) {
        profileName[0] = profileName[0].toUpper();
    }

    // Handle collisions
    QString baseName = profileName;
    int suffix = 2;
    while (profileExists(profileName)) {
        profileName = QString("%1-%2").arg(baseName).arg(suffix++);
    }

    qDebug() << "UrlHandler::createProfile - Creating profile files for:" << profileName;

    // Create profile directory structure
    QDir().mkpath(mudlet::getMudletPath(enums::profileXmlFilesPath, profileName));
    QDir().mkpath(mudlet::getMudletPath(enums::profileDataItemPath, profileName, ""));

    // Write persistent data
    mudlet::self()->writeProfileData(profileName, "url", info.host);
    mudlet::self()->writeProfileData(profileName, "port", QString::number(info.port));
    if (!info.username.isEmpty()) {
        mudlet::self()->writeProfileData(profileName, "login", info.username);
    }

    return profileName;
}

bool UrlHandler::profileExists(const QString& profileName)
{
    // Check if it's a predefined game
    if (TGameDetails::keys().contains(profileName)) {
        return true;
    }

    // Check if the profile directory exists
    QDir profilesDir(mudlet::getMudletPath(enums::profilesPath));
    return profilesDir.exists(profileName);
}
