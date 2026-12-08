#include "ipcserver.h"

#include <QJsonDocument>
#include <QJsonParseError>

namespace {
constexpr int kProtocolVersion = 1;
constexpr qsizetype kMaximumFrameBytes = 1024 * 1024;
}

LamerIpcServer::LamerIpcServer(QObject *parent) : QObject(parent)
{
    connect(&server_, &QLocalServer::newConnection, this, &LamerIpcServer::acceptConnections);
}

bool LamerIpcServer::listen(const QString &serverName, QString *error)
{
    QLocalServer::removeServer(serverName); // stale endpoint cleanup; no user data is removed
    if (server_.listen(serverName))
        return true;
    if (error) *error = server_.errorString();
    return false;
}

void LamerIpcServer::close()
{
    for (auto *client : buffers_.keys()) {
        client->disconnectFromServer();
        client->deleteLater();
    }
    buffers_.clear();
    server_.close();
}

void LamerIpcServer::acceptConnections()
{
    while (auto *client = server_.nextPendingConnection()) {
        buffers_.insert(client, {});
        connect(client, &QLocalSocket::readyRead, this, [this, client] { readClient(client); });
        connect(client, &QLocalSocket::disconnected, this, [this, client] {
            buffers_.remove(client);
            client->deleteLater();
            emit clientDisconnected();
        });
        emit clientConnected();
    }
}

void LamerIpcServer::readClient(QLocalSocket *client)
{
    if (!buffers_.contains(client))
        return;
    QByteArray &buffer = buffers_[client];
    buffer += client->readAll();
    if (buffer.size() > kMaximumFrameBytes) {
        client->disconnectFromServer();
        return;
    }
    while (true) {
        const qsizetype newline = buffer.indexOf('\n');
        if (newline < 0)
            break;
        const QByteArray frame = buffer.left(newline);
        buffer.remove(0, newline + 1);
        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(frame, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            writeMessage(client, {{QStringLiteral("ok"), false},
                                  {QStringLiteral("error"), QStringLiteral("Malformed JSON request.")}});
            continue;
        }
        QJsonObject request = document.object();
        if (request.value(QStringLiteral("protocol")).toInt(-1) != kProtocolVersion) {
            writeMessage(client, {{QStringLiteral("ok"), false},
                                  {QStringLiteral("error"), QStringLiteral("Unsupported IPC protocol version.")},
                                  {QStringLiteral("protocol"), kProtocolVersion}});
            continue;
        }
        emit requestReceived(request, client);
    }
}

void LamerIpcServer::writeMessage(QLocalSocket *client, const QJsonObject &message)
{
    if (!client || client->state() != QLocalSocket::ConnectedState)
        return;
    QByteArray frame = QJsonDocument(message).toJson(QJsonDocument::Compact);
    frame += '\n';
    if (frame.size() <= kMaximumFrameBytes)
        client->write(frame);
}

void LamerIpcServer::publish(const QJsonObject &event)
{
    QJsonObject message = event;
    message.insert(QStringLiteral("protocol"), kProtocolVersion);
    message.insert(QStringLiteral("kind"), QStringLiteral("event"));
    for (auto *client : buffers_.keys())
        writeMessage(client, message);
}
