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

#include "acpclient.h"

#include <QJsonDocument>

#include "klogg_version.h"
#include "log.h"

namespace {
constexpr int ProtocolVersion = 1;
constexpr int LoginRequiredCode = -32000;
constexpr int MaxErrorOutput = 2000;

QString errorText( const QJsonObject& error )
{
    auto text = error.value( "message" ).toString();
    const auto data = error.value( "data" );
    const auto details = data.isString() ? data.toString()
                                         : data.toObject().value( "message" ).toString(
                                             data.toObject().value( "details" ).toString() );
    if ( !details.isEmpty() && details != text ) {
        text.append( ": " ).append( details );
    }
    return text;
}
} // namespace

AcpClient::AcpClient( QObject* parent )
    : QObject( parent )
{
}

AcpClient::~AcpClient()
{
    blockSignals( true );
    stop();
}

AcpClient::State AcpClient::state() const
{
    return state_;
}

void AcpClient::setState( State state )
{
    if ( state_ != state ) {
        state_ = state;
        Q_EMIT stateChanged( state );
    }
}

QString AcpClient::sessionId() const
{
    return sessionId_;
}

void AcpClient::start( const Settings& settings )
{
    stop();
    settings_ = settings;
    setState( State::Starting );

    process_ = new QProcess( this );
    process_->setProcessEnvironment( settings.environment );
    process_->setWorkingDirectory( settings.workingDirectory );
    connect( process_, &QProcess::readyReadStandardOutput, this, &AcpClient::readMessages );
    connect( process_, &QProcess::readyReadStandardError, this, [ this ] {
        errorOutput_.append( process_->readAllStandardError() );
        errorOutput_ = errorOutput_.right( MaxErrorOutput );
    } );
    connect( process_, &QProcess::errorOccurred, this, [ this ]( QProcess::ProcessError error ) {
        if ( error == QProcess::FailedToStart ) {
            fail( process_->errorString() );
        }
    } );
    connect( process_, QOverload<int, QProcess::ExitStatus>::of( &QProcess::finished ), this,
             [ this ]( int code ) {
                 const auto details = QString::fromUtf8( errorOutput_ ).trimmed();
                 fail( details.isEmpty()
                           ? tr( "The assistant has stopped with code %1." ).arg( code )
                           : details );
             } );
    process_->start( settings.command.front(), settings.command.mid( 1 ) );

    request( "initialize",
             { { "protocolVersion", ProtocolVersion },
               { "clientCapabilities",
                 QJsonObject{ { "auth", QJsonObject{ { "terminal", true } } },
                              { "_meta", QJsonObject{ { "terminal-auth", true } } } } },
               { "clientInfo", QJsonObject{ { "name", "klogg" },
                                            { "title", "klogg" },
                                            { "version", QString{ kloggVersion() } } } } },
             [ this ]( const auto& result, const auto& error ) {
                 if ( !error.isEmpty() ) {
                     fail( errorText( error ) );
                     return;
                 }
                 if ( result.value( "protocolVersion" ).toInt() != ProtocolVersion ) {
                     fail( tr( "This version of the assistant is not supported." ) );
                     return;
                 }
                 loginMethods_ = result.value( "authMethods" ).toArray();
                 setCapabilities( result.value( "agentCapabilities" ).toObject() );
                 if ( settings_.isLogin && !loginMethods_.isEmpty() ) {
                     setState( State::LoginRequired );
                     Q_EMIT loginRequired( loginMethods_ );
                     return;
                 }
                 openSession( settings_.sessionId );
             } );
}

void AcpClient::stop()
{
    handlers_.clear();
    sessionId_.clear();
    ++sessionCount_;
    loginMethods_ = {};
    setCapabilities( {} );
    errorOutput_.clear();

    if ( process_ ) {
        process_->disconnect( this );
        // Agents quit when their input is closed. The rest is killed, but not
        // before they had a chance to stop their own children.
        process_->closeWriteChannel();
        process_->terminate();
        if ( !process_->waitForFinished( 1000 ) ) {
            process_->kill();
            process_->waitForFinished( 1000 );
        }
        // May be called from one of its signals
        process_->deleteLater();
        process_ = nullptr;
    }
    setState( State::Stopped );
}

void AcpClient::fail( const QString& message )
{
    LOG_WARNING << "Assistant failed: " << message;
    stop();
    Q_EMIT failed( message );
}

void AcpClient::setCapabilities( const QJsonObject& capabilities )
{
    const auto sessions = capabilities.value( "sessionCapabilities" ).toObject();
    canLogOut_ = capabilities.value( "auth" ).toObject().contains( "logout" );
    canLoadSessions_ = capabilities.value( "loadSession" ).toBool();
    canListSessions_ = sessions.contains( "list" );
    canCloseSessions_ = sessions.contains( "close" );
    canDeleteSessions_ = sessions.contains( "delete" );
}

void AcpClient::openSession( const QString& id )
{
    if ( !sessionId_.isEmpty() && canCloseSessions_ ) {
        request( "session/close", { { "sessionId", sessionId_ } }, []( const auto&, const auto& ) {} );
    }
    if ( !id.isEmpty() && !canLoadSessions_ ) {
        sessionId_.clear();
        Q_EMIT sessionLost();
        openSession();
        return;
    }
    // The messages of an earlier session come before the answer
    sessionId_ = id;
    const auto count = ++sessionCount_;
    setState( State::Starting );

    QJsonObject params{ { "cwd", settings_.workingDirectory },
                        { "mcpServers", settings_.mcpServers } };
    if ( !id.isEmpty() ) {
        params.insert( "sessionId", id );
    }
    request( id.isEmpty() ? "session/new" : "session/load", params,
             [ this, count, id ]( const auto& result, const auto& error ) {
                 if ( count != sessionCount_ ) {
                     return;
                 }
                 if ( error.value( "code" ).toInt() == LoginRequiredCode ) {
                     setState( State::LoginRequired );
                     Q_EMIT loginRequired( loginMethods_ );
                     return;
                 }
                 if ( !error.isEmpty() && !id.isEmpty() ) {
                     LOG_WARNING << "Assistant lost a session: " << errorText( error );
                     sessionId_.clear();
                     Q_EMIT sessionLost();
                     openSession();
                     return;
                 }
                 if ( !error.isEmpty() ) {
                     fail( errorText( error ) );
                     return;
                 }
                 if ( id.isEmpty() ) {
                     sessionId_ = result.value( "sessionId" ).toString();
                 }
                 // Before the options, so that they can be changed
                 setState( State::Ready );
                 Q_EMIT configOptionsChanged( result.value( "configOptions" ).toArray() );
             } );
}

void AcpClient::setMcpServers( const QJsonArray& servers )
{
    settings_.mcpServers = servers;
}

void AcpClient::listSessions()
{
    if ( !canListSessions_ || !canLoadSessions_ ) {
        Q_EMIT sessionsListed( {}, false );
        return;
    }
    request( "session/list", { { "cwd", settings_.workingDirectory } },
             [ this ]( const auto& result, const auto& ) {
                 Q_EMIT sessionsListed( result.value( "sessions" ).toArray(), canDeleteSessions_ );
             } );
}

void AcpClient::deleteSession( const QString& id )
{
    request( "session/delete", { { "sessionId", id } }, [ this ]( const auto&, const auto& error ) {
        if ( !error.isEmpty() ) {
            Q_EMIT failed( errorText( error ) );
        }
        listSessions();
    } );
}

void AcpClient::authenticate( const QString& methodId )
{
    setState( State::Starting );
    request( "authenticate", { { "methodId", methodId } },
             [ this ]( const auto&, const auto& error ) {
                 if ( !error.isEmpty() ) {
                     fail( errorText( error ) );
                     return;
                 }
                 openSession( settings_.sessionId );
             } );
}

void AcpClient::logOut()
{
    if ( !canLogOut_ ) {
        Q_EMIT loggedOut( {} );
        return;
    }
    request( "logout", {}, [ this ]( const auto&, const auto& error ) {
        Q_EMIT loggedOut( error.isEmpty() ? QString{} : errorText( error ) );
    } );
}

void AcpClient::sendPrompt( const QJsonArray& content )
{
    if ( state_ != State::Ready ) {
        return;
    }
    setState( State::Busy );
    request( "session/prompt", { { "sessionId", sessionId_ }, { "prompt", content } },
             [ this, count = sessionCount_ ]( const auto& result, const auto& error ) {
                 if ( count != sessionCount_ ) {
                     return;
                 }
                 if ( error.value( "code" ).toInt() == LoginRequiredCode ) {
                     setState( State::LoginRequired );
                     Q_EMIT loginRequired( loginMethods_ );
                     return;
                 }
                 // The session survives errors such as a used up quota
                 setState( State::Ready );
                 if ( !error.isEmpty() ) {
                     Q_EMIT failed( errorText( error ) );
                 }
                 Q_EMIT promptFinished( result.value( "stopReason" ).toString() );
             } );
}

void AcpClient::cancelPrompt()
{
    if ( state_ == State::Busy ) {
        write( { { "jsonrpc", "2.0" },
                 { "method", "session/cancel" },
                 { "params", QJsonObject{ { "sessionId", sessionId_ } } } } );
    }
}

void AcpClient::setConfigOption( const QString& id, const QString& value )
{
    request( "session/set_config_option",
             { { "sessionId", sessionId_ }, { "configId", id }, { "value", value } },
             [ this, count = sessionCount_ ]( const auto& result, const auto& error ) {
                 if ( count != sessionCount_ ) {
                     return;
                 }
                 if ( !error.isEmpty() ) {
                     Q_EMIT failed( errorText( error ) );
                     return;
                 }
                 Q_EMIT configOptionsChanged( result.value( "configOptions" ).toArray() );
             } );
}

void AcpClient::answerPermission( const QJsonValue& requestId, const QString& optionId )
{
    const auto outcome
        = optionId.isEmpty()
              ? QJsonObject{ { "outcome", "cancelled" } }
              : QJsonObject{ { "outcome", "selected" }, { "optionId", optionId } };
    write( { { "jsonrpc", "2.0" },
             { "id", requestId },
             { "result", QJsonObject{ { "outcome", outcome } } } } );
}

void AcpClient::request( const QString& method, const QJsonObject& params, Handler handler )
{
    const auto id = nextRequestId_++;
    handlers_.emplace( id, std::move( handler ) );
    write( { { "jsonrpc", "2.0" }, { "id", id }, { "method", method }, { "params", params } } );
}

void AcpClient::write( const QJsonObject& message )
{
    if ( process_ ) {
        process_->write( QJsonDocument( message ).toJson( QJsonDocument::Compact ) + '\n' );
    }
}

void AcpClient::readMessages()
{
    // A handler may stop the process
    while ( process_ && process_->canReadLine() ) {
        const auto message = QJsonDocument::fromJson( process_->readLine() ).object();
        if ( message.contains( "method" ) ) {
            handleRequest( message );
            continue;
        }

        const auto handler = handlers_.find( message.value( "id" ).toInt( -1 ) );
        if ( handler != handlers_.end() ) {
            const auto handle = std::move( handler->second );
            handlers_.erase( handler );
            handle( message.value( "result" ).toObject(), message.value( "error" ).toObject() );
        }
    }
}

void AcpClient::handleRequest( const QJsonObject& message )
{
    const auto method = message.value( "method" ).toString();
    const auto params = message.value( "params" ).toObject();

    if ( method == QLatin1String( "session/update" ) ) {
        if ( params.value( "sessionId" ).toString() != sessionId_ ) {
            return;
        }
        handleUpdate( params.value( "update" ).toObject() );
    }
    else if ( method == QLatin1String( "session/request_permission" ) ) {
        Q_EMIT permissionRequested( message.value( "id" ), params.value( "toolCall" ).toObject(),
                                    params.value( "options" ).toArray() );
    }
    else if ( message.contains( "id" ) ) {
        write( { { "jsonrpc", "2.0" },
                 { "id", message.value( "id" ) },
                 { "error", QJsonObject{ { "code", -32601 },
                                         { "message", "Method not found: " + method } } } } );
    }
}

void AcpClient::handleUpdate( const QJsonObject& update )
{
    const auto type = update.value( "sessionUpdate" ).toString();
    if ( type == QLatin1String( "agent_message_chunk" ) ) {
        Q_EMIT messageReceived(
            update.value( "content" ).toObject().value( "text" ).toString() );
    }
    else if ( type == QLatin1String( "user_message_chunk" ) ) {
        // Agents may also repeat a question which was just asked
        if ( state_ == State::Starting ) {
            Q_EMIT questionReceived(
                update.value( "content" ).toObject().value( "text" ).toString() );
        }
    }
    else if ( type == QLatin1String( "tool_call" )
              || type == QLatin1String( "tool_call_update" ) ) {
        Q_EMIT toolCallChanged( update );
    }
    else if ( type == QLatin1String( "config_option_update" ) ) {
        Q_EMIT configOptionsChanged( update.value( "configOptions" ).toArray() );
    }
}
