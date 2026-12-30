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

#include "mcpservers.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

#include "agentcommand.h"

namespace {
QString tr( const char* text )
{
    return QCoreApplication::translate( "McpServers", text );
}

QJsonArray toNamedValues( const QJsonObject& object )
{
    QJsonArray values;
    for ( auto it = object.begin(); it != object.end(); ++it ) {
        values.append( QJsonObject{ { "name", it.key() }, { "value", it.value().toString() } } );
    }
    return values;
}
} // namespace

McpServers McpServers::parse( const QString& json, const QProcessEnvironment& environment )
{
    McpServers result;
    if ( json.trimmed().isEmpty() ) {
        return result;
    }

    const auto fail = []( const QString& message ) {
        McpServers failed;
        failed.error = message;
        return failed;
    };

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson( json.toUtf8(), &parseError );
    if ( !document.isObject() ) {
        return fail( tr( "This is not valid JSON: %1" ).arg( parseError.errorString() ) );
    }

    auto servers = document.object();
    if ( servers.contains( "mcpServers" ) ) {
        servers = servers.value( "mcpServers" ).toObject();
    }

    for ( auto it = servers.begin(); it != servers.end(); ++it ) {
        const auto name = it.key();
        const auto server = it.value().toObject();
        if ( name == QLatin1String( LogToolsServerName ) ) {
            return fail( tr( "The name \"%1\" is taken by the log tools of klogg." ).arg( name ) );
        }

        const auto url = server.value( "url" ).toString();
        const auto command = server.value( "command" ).toString();
        if ( !url.isEmpty() ) {
            const auto type = server.value( "type" ).toString() == QLatin1String( "sse" )
                                  ? QStringLiteral( "sse" )
                                  : QStringLiteral( "http" );
            result.servers.append( QJsonObject{
                { "type", type },
                { "name", name },
                { "url", url },
                { "headers", toNamedValues( server.value( "headers" ).toObject() ) } } );
        }
        else if ( !command.isEmpty() ) {
            // Quoted, because a program is not a command line here
            const auto program = resolveAgentCommand( '"' + command + '"', environment );
            if ( program.isEmpty() ) {
                return fail( tr( "Cannot find the program \"%1\" of \"%2\"." )
                                 .arg( command, name ) );
            }
            result.servers.append(
                QJsonObject{ { "name", name },
                             { "command", program.front() },
                             { "args", server.value( "args" ).toArray() },
                             { "env", toNamedValues( server.value( "env" ).toObject() ) } } );
        }
        else {
            return fail( tr( "\"%1\" needs a \"command\" or a \"url\"." ).arg( name ) );
        }
    }
    return result;
}
