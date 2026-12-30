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

#include "logtoolsserver.h"

#include <QCoreApplication>
#include <QFutureWatcher>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPointer>
#include <QUuid>
#include <QtConcurrent>

#include "klogg_version.h"
#include "log.h"
#include "mcpbridge.h"
#include "mcpservers.h"

namespace {
void send( QLocalSocket* socket, const QJsonObject& message )
{
    socket->write( QJsonDocument( message ).toJson( QJsonDocument::Compact ) + '\n' );
}

void sendResult( QLocalSocket* socket, const QJsonValue& id, const QJsonObject& result )
{
    send( socket, { { "jsonrpc", "2.0" }, { "id", id }, { "result", result } } );
}
} // namespace

LogToolsServer::LogToolsServer( LogToolsContext& context, QObject* parent )
    : QObject( parent )
    , tools_( context )
    , server_( new QLocalServer( this ) )
    , isCancelled_( std::make_shared<std::atomic_bool>( false ) )
{
    server_->setSocketOptions( QLocalServer::UserAccessOption );
    connect( server_, &QLocalServer::newConnection, this, [ this ] {
        while ( auto* socket = server_->nextPendingConnection() ) {
            connect( socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater );
            connect( socket, &QLocalSocket::readyRead, this, [ this, socket ] {
                while ( socket->canReadLine() ) {
                    const auto message = QJsonDocument::fromJson( socket->readLine() );
                    if ( message.isObject() ) {
                        handleMessage( socket, message.object() );
                    }
                }
            } );
        }
    } );
}

LogToolsServer::~LogToolsServer()
{
    *isCancelled_ = true;
}

void LogToolsServer::start()
{
    const auto name = "klogg-" + QUuid::createUuid().toString( QUuid::WithoutBraces );
    if ( !server_->isListening() && !server_->listen( name ) ) {
        LOG_ERROR << "Cannot start the log tools: " << server_->errorString();
    }
}

void LogToolsServer::stop()
{
    server_->close();
}

QString LogToolsServer::socketName() const
{
    return server_->fullServerName();
}

QJsonObject LogToolsServer::description() const
{
    if ( !server_->isListening() ) {
        return {};
    }
    return { { "name", LogToolsServerName },
             { "command", QCoreApplication::applicationFilePath() },
             { "args", QJsonArray{ McpBridgeOption, socketName() } },
             { "env", QJsonArray{} } };
}

void LogToolsServer::handleMessage( QLocalSocket* socket, const QJsonObject& message )
{
    const auto id = message.value( "id" );
    if ( id.isUndefined() ) {
        // Notifications need no answer
        return;
    }

    const auto method = message.value( "method" ).toString();
    const auto params = message.value( "params" ).toObject();

    if ( method == QLatin1String( "initialize" ) ) {
        sendResult( socket, id,
                    { { "protocolVersion", params.value( "protocolVersion" ) },
                      { "capabilities", QJsonObject{ { "tools", QJsonObject{} } } },
                      { "serverInfo", QJsonObject{ { "name", LogToolsServerName },
                                                   { "version", QString{ kloggVersion() } } } } } );
    }
    else if ( method == QLatin1String( "ping" ) ) {
        sendResult( socket, id, {} );
    }
    else if ( method == QLatin1String( "tools/list" ) ) {
        sendResult( socket, id, { { "tools", LogTools::descriptions() } } );
    }
    else if ( method == QLatin1String( "tools/call" ) ) {
        // The watcher keeps the task and with it the log data until it is deleted in this
        // thread, even when the file is closed in the meantime
        const auto task = std::make_shared<LogTools::Task>( tools_.prepare(
            params.value( "name" ).toString(), params.value( "arguments" ).toObject() ) );
        auto* watcher = new QFutureWatcher<LogTools::Result>( QCoreApplication::instance() );
        connect( watcher, &QFutureWatcherBase::finished, watcher,
                 [ watcher, task, id, target = QPointer<QLocalSocket>( socket ) ] {
                     const auto result = watcher->result();
                     if ( target ) {
                         sendResult(
                             target, id,
                             { { "content", QJsonArray{ QJsonObject{ { "type", "text" },
                                                                     { "text", result.text } } } },
                               { "isError", result.isError } } );
                     }
                     watcher->deleteLater();
                 } );
        watcher->setFuture( QtConcurrent::run(
            [ run = task.get(), isCancelled = isCancelled_ ] { return ( *run )( *isCancelled ); } ) );
    }
    else {
        send( socket,
              { { "jsonrpc", "2.0" },
                { "id", id },
                { "error", QJsonObject{ { "code", -32601 },
                                        { "message", "Method not found: " + method } } } } );
    }
}
