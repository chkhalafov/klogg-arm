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
        // Earlier session to go on with, or empty for a new one
        QString sessionId;
        // Asks for a login even if the agent could go on without one
        bool isLogin = false;
    };

    explicit AcpClient( QObject* parent = nullptr );
    ~AcpClient() override;

    State state() const;
    QString sessionId() const;

    void start( const Settings& settings );
    void stop();

    // Starts a new session, or goes on with an earlier one. The old one is closed.
    // Tells with sessionLost if it has to start a new one instead.
    void openSession( const QString& id = {} );
    // For the sessions which get opened from now on
    void setMcpServers( const QJsonArray& servers );
    void deleteSession( const QString& id );
    void listSessions();
    void authenticate( const QString& methodId );
    // Forgets the login, if the agent can do that. Ends with loggedOut.
    void logOut();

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
    // The error is empty if all went well
    void loggedOut( const QString& error );
    void messageReceived( const QString& text );
    // Only when an earlier session gets opened again
    void questionReceived( const QString& text );
    void sessionsListed( const QJsonArray& sessions, bool canDelete );
    void sessionLost();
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
    void setCapabilities( const QJsonObject& capabilities );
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
    bool canLogOut_ = false;
    bool canLoadSessions_ = false;
    bool canListSessions_ = false;
    bool canCloseSessions_ = false;
    bool canDeleteSessions_ = false;
    // Tells answers for the latest session from those for one which was left already
    int sessionCount_ = 0;
};

#endif
