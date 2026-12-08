#pragma once

#include <QObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QJsonObject>
#include <QHash>

class LamerIpcServer final : public QObject
{
    Q_OBJECT
public:
    explicit LamerIpcServer(QObject *parent = nullptr);
    bool listen(const QString &serverName, QString *error = nullptr);
    void close();
    void publish(const QJsonObject &event);

signals:
    void requestReceived(const QJsonObject &request, QLocalSocket *client);
    void clientConnected();
    void clientDisconnected();

private:
    void acceptConnections();
    void readClient(QLocalSocket *client);
    void writeMessage(QLocalSocket *client, const QJsonObject &message);

    QLocalServer server_;
    QHash<QLocalSocket *, QByteArray> buffers_;
};
