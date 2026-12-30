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
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>

#include "agentcommand.h"

namespace {
QString tr( const char* text )
{
    return QCoreApplication::translate( "McpServers", text );
}

// The format of VS Code allows comments and commas before a closing bracket
QString toPlainJson( const QString& text )
{
    QString result;
    auto isInString = false;
    for ( auto i = 0; i < text.size(); ++i ) {
        const auto symbol = text.at( i );
        const auto next = i + 1 < text.size() ? text.at( i + 1 ) : QChar{};
        if ( isInString ) {
            result.append( symbol );
            if ( symbol == '\\' && !next.isNull() ) {
                result.append( next );
                ++i;
            }
            isInString = symbol != '"';
        }
        else if ( symbol == '/' && ( next == '/' || next == '*' ) ) {
            const auto isLine = next == '/';
            const auto end = text.indexOf( isLine ? "\n" : "*/", i + 2 );
            if ( end < 0 ) {
                break;
            }
            i = static_cast<int>( end ) + ( isLine ? -1 : 1 );
        }
        else {
            if ( symbol == '}' || symbol == ']' ) {
                const auto trimmed = result.trimmed();
                if ( trimmed.endsWith( ',' ) ) {
                    result = trimmed.left( trimmed.size() - 1 );
                }
            }
            result.append( symbol );
            isInString = symbol == '"';
        }
    }
    return result;
}

// Fills in ${env:NAME}, ${NAME} and ${userHome}
QString expanded( QString text, const QProcessEnvironment& environment, QStringList& unknown )
{
    static const QRegularExpression variable( "\\$\\{(env:)?([^}]+)\\}" );
    auto position = 0;
    for ( auto match = variable.match( text ); match.hasMatch();
          match = variable.match( text, position ) ) {
        const auto name = match.captured( 2 );
        QString value;
        if ( name == QLatin1String( "userHome" ) ) {
            value = QDir::homePath();
        }
        else if ( environment.contains( name ) ) {
            value = environment.value( name );
        }
        else {
            unknown << match.captured();
        }
        text.replace( match.capturedStart(), match.capturedLength(), value );
        position = static_cast<int>( match.capturedStart() + value.size() );
    }
    return text;
}

QJsonValue expanded( const QJsonValue& value, const QProcessEnvironment& environment,
                     QStringList& unknown )
{
    if ( value.isString() ) {
        return expanded( value.toString(), environment, unknown );
    }
    if ( value.isArray() ) {
        QJsonArray result;
        for ( const auto& item : value.toArray() ) {
            result.append( expanded( item, environment, unknown ) );
        }
        return result;
    }
    if ( value.isObject() ) {
        auto result = value.toObject();
        for ( auto it = result.begin(); it != result.end(); ++it ) {
            it.value() = expanded( QJsonValue( it.value() ), environment, unknown );
        }
        return result;
    }
    return value;
}

QJsonArray toNamedValues( const QJsonObject& object )
{
    QJsonArray values;
    for ( auto it = object.begin(); it != object.end(); ++it ) {
        // Numbers and booleans are common in "env"
        values.append( QJsonObject{ { "name", it.key() },
                                    { "value", it.value().toVariant().toString() } } );
    }
    return values;
}
} // namespace

QString McpServers::filePath()
{
    return QStandardPaths::writableLocation( QStandardPaths::AppLocalDataLocation ) + "/mcp.json";
}

QString McpServers::readFile()
{
    QFile file( filePath() );
    return file.open( QIODevice::ReadOnly ) ? QString::fromUtf8( file.readAll() ) : QString{};
}

QString McpServers::writeFile( const QString& json )
{
    QDir().mkpath( QFileInfo( filePath() ).path() );
    QSaveFile file( filePath() );
    if ( !file.open( QIODevice::WriteOnly ) ) {
        return file.errorString();
    }
    // May hold tokens
    file.setPermissions( QFile::ReadOwner | QFile::WriteOwner );
    file.write( json.toUtf8() );
    return file.commit() ? QString{} : file.errorString();
}

McpServers McpServers::parse( const QString& json, const QProcessEnvironment& environment )
{
    McpServers result;
    if ( json.trimmed().isEmpty() ) {
        return result;
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson( toPlainJson( json ).toUtf8(), &parseError );
    if ( !document.isObject() ) {
        result.error = tr( "This is not valid JSON: %1" ).arg( parseError.errorString() );
        return result;
    }

    auto servers = document.object();
    for ( const auto* key : { "mcpServers", "servers" } ) {
        if ( servers.value( key ).isObject() ) {
            servers = servers.value( key ).toObject();
            break;
        }
    }

    QStringList errors;
    for ( auto it = servers.begin(); it != servers.end(); ++it ) {
        const auto name = it.key();
        if ( name == QLatin1String( LogToolsServerName ) ) {
            errors << tr( "The name \"%1\" is taken by the log tools of klogg." ).arg( name );
            continue;
        }

        QStringList unknown;
        const auto server
            = expanded( QJsonValue( it.value() ), environment, unknown ).toObject();
        if ( server.value( "disabled" ).toBool() ) {
            continue;
        }
        if ( !unknown.isEmpty() ) {
            errors << tr( "\"%1\" uses %2, which has no value here." )
                          .arg( name, unknown.join( ", " ) );
            continue;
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
                errors << tr( "Cannot find the program \"%1\" of \"%2\"." )
                                 .arg( command, name );
                continue;
            }
            result.servers.append(
                QJsonObject{ { "name", name },
                             { "command", program.front() },
                             { "args", server.value( "args" ).toArray() },
                             { "env", toNamedValues( server.value( "env" ).toObject() ) } } );
        }
        else {
            errors << tr( "\"%1\" needs a \"command\" or a \"url\"." ).arg( name );
        }
    }
    result.error = errors.join( '\n' );
    return result;
}
