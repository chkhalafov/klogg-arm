/*
 * Copyright (C) 2026 klogg contributors
 *
 * This file is part of klogg.
 *
 * klogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * klogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with klogg.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef KLOGG_ACPCLIENT_H
#define KLOGG_ACPCLIENT_H

#include <functional>
#include <unordered_map>

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QStringList>

// Client side of the Agent Client Protocol (https://agentclientprotocol.com), which
// connects applications to AI agents such as the GitHub Copilot CLI.
class AcpClient : public QObject {
    Q_OBJECT

  public:
    enum class State { Stopped, Starting, LoginRequired, Ready, Busy };

    struct Settings {
        // Program with its arguments
        QStringList command;
        QProcessEnvironment environment;
        QString workingDirectory;
        QJsonArray mcpServers;
    };

    explicit AcpClient( QObject* parent = nullptr );
    ~AcpClient() override;

    State state() const;

    void start( const Settings& settings );
    void stop();

    // Tries to open a session again, after a login outside of klogg
    void openSession();
    void authenticate( const QString& methodId );

    void sendPrompt( const QJsonArray& content );
    // Asks the agent to stop. Permission requests must be answered by the caller.
    void cancelPrompt();

    void setConfigOption( const QString& id, const QString& value );

    // An empty option means that the turn was cancelled
    void answerPermission( const QJsonValue& requestId, const QString& optionId );

  Q_SIGNALS:
    void stateChanged( AcpClient::State state );
    // Methods as described by the protocol
    void loginRequired( const QJsonArray& methods );
    void messageReceived( const QString& text );
    // New tool call, or changed fields of a known one
    void toolCallChanged( const QJsonObject& toolCall );
    void permissionRequested( const QJsonValue& requestId, const QJsonObject& toolCall,
                              const QJsonArray& options );
    void configOptionsChanged( const QJsonArray& options );
    void promptFinished( const QString& stopReason );
    void failed( const QString& message );

  private:
    using Handler = std::function<void( const QJsonObject& result, const QJsonObject& error )>;

    void setState( State state );
    void request( const QString& method, const QJsonObject& params, Handler handler );
    void write( const QJsonObject& message );
    void readMessages();
    void handleRequest( const QJsonObject& message );
    void handleUpdate( const QJsonObject& update );
    void fail( const QString& message );

    State state_ = State::Stopped;
    Settings settings_;
    QProcess* process_ = nullptr;
    QByteArray errorOutput_;

    int nextRequestId_ = 0;
    std::unordered_map<int, Handler> handlers_;

    QString sessionId_;
    QJsonArray loginMethods_;
};

#endif
