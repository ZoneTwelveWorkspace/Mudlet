#ifndef URLHANDLER_H
#define URLHANDLER_H

#include <QUrl>
#include <QString>

class UrlHandler {
public:
    struct ConnectionInfo {
        QString host;
        int port = 23;
        QString username;
        QString password;
        bool valid = false;
        QString scheme;
    };

    static ConnectionInfo parseUrl(const QUrl& url);
    static QString findMatchingProfile(const ConnectionInfo& info);
    static QString createProfile(const ConnectionInfo& info);

private:
    static bool profileExists(const QString& profileName);
};

#endif // URLHANDLER_H
