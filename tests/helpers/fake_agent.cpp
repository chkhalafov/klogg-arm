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

// Stands in for an AI agent: speaks just enough of the Agent Client Protocol to
// ask for a login, ask for a permission, answer and remember one earlier chat.

#include <iostream>
#include <string>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
void send( QJsonObject message )
{
    message.insert( "jsonrpc", "2.0" );
    std::cout << QJsonDocument( message ).toJson( QJsonDocument::Compact ).toStdString()
              << std::endl;
}

void update( const QJsonObject& content )
{
    send( { { "method", "session/update" },
            { "params", QJsonObject{ { "sessionId", "s" }, { "update", content } } } } );
}

void say( const QString& text )
{
    update( { { "sessionUpdate", "agent_message_chunk" },
              { "content", QJsonObject{ { "type", "text" }, { "text", text } } } } );
}

QJsonArray options( const QString& permission )
{
    const QJsonArray choices{ QJsonObject{ { "value", "off" }, { "name", "Manual" } },
                              QJsonObject{ { "value", "on" }, { "name", "Allow all" } } };
    return { QJsonObject{ { "type", "select" },
                          { "id", "allow_all" },
                          { "name", "Permissions" },
                          { "category", "permissions" },
                          { "currentValue", permission },
                          { "options", choices } } };
}
} // namespace

int main()
{
    auto isLoggedIn = false;
    QJsonValue promptId;
    std::string line;
    while ( std::getline( std::cin, line ) ) {
        const auto message = QJsonDocument::fromJson( QByteArray::fromStdString( line ) ).object();
        const auto id = message.value( "id" );
        const auto method = message.value( "method" ).toString();
        const auto params = message.value( "params" ).toObject();
        if ( method == "initialize" ) {
            const QJsonObject sessions{ { "list", QJsonObject{} }, { "close", QJsonObject{} } };
            const QJsonObject capabilities{ { "auth", QJsonObject{ { "logout", QJsonObject{} } } },
                                            { "loadSession", true },
                                            { "sessionCapabilities", sessions } };
            const QJsonObject login{ { "id", "login" }, { "name", "Log in" } };
            send( { { "id", id },
                    { "result", QJsonObject{ { "protocolVersion", 1 },
                                             { "agentCapabilities", capabilities },
                                             { "authMethods", QJsonArray{ login } } } } } );
        }
        else if ( method == "authenticate" ) {
            isLoggedIn = true;
            send( { { "id", id }, { "result", QJsonObject{} } } );
        }
        else if ( method == "logout" ) {
            send( { { "id", id },
                    { "error", QJsonObject{ { "code", 1 }, { "message", "No keychain" } } } } );
        }
        else if ( method == "session/new" && !isLoggedIn ) {
            send( { { "id", id },
                    { "error",
                      QJsonObject{ { "code", -32000 }, { "message", "Login required" } } } } );
        }
        else if ( method == "session/new" ) {
            send( { { "id", id },
                    { "result", QJsonObject{ { "sessionId", "s" },
                                             { "configOptions", options( "off" ) } } } } );
        }
        else if ( method == "session/list" ) {
            const QJsonObject session{ { "sessionId", "s" },
                                       { "title", "Old question" },
                                       { "updatedAt", "2026-12-30T10:00:00.000Z" } };
            send( { { "id", id }, { "result", QJsonObject{ { "sessions", QJsonArray{ session } } } } } );
        }
        else if ( method == "session/load" ) {
            update( { { "sessionUpdate", "user_message_chunk" },
                      { "content", QJsonObject{ { "type", "text" }, { "text", "Old question" } } } } );
            say( "Old answer" );
            send( { { "id", id },
                    { "result", QJsonObject{ { "configOptions", options( "off" ) } } } } );
        }
        else if ( method == "session/set_config_option" ) {
            const auto value = params.value( "value" ).toString();
            send( { { "id", id }, { "result", QJsonObject{ { "configOptions", options( value ) } } } } );
        }
        else if ( method == "session/prompt" ) {
            promptId = id;
            const auto prompt = params.value( "prompt" ).toArray();
            say( "You said **" + prompt.first().toObject().value( "text" ).toString() + "**. " );
            const auto hasTranscript = prompt.last().toObject().value( "text" ).toString().contains(
                "User: hello\n\nAssistant: You said **hello**. " );
            if ( hasTranscript ) {
                say( "I know the chat. " );
            }
            const QJsonObject allow{ { "optionId", "yes" }, { "name", "Allow" } };
            send( { { "id", "permission" },
                    { "method", "session/request_permission" },
                    { "params",
                      QJsonObject{ { "sessionId", "s" },
                                   { "toolCall", QJsonObject{ { "toolCallId", "1" },
                                                              { "title", "Launch" } } },
                                   { "options", QJsonArray{ allow } } } } } );
        }
        else if ( id == QJsonValue( "permission" ) ) {
            const auto outcome
                = message.value( "result" ).toObject().value( "outcome" ).toObject();
            const auto isAllowed = outcome.value( "optionId" ) == QJsonValue( "yes" );
            if ( isAllowed ) {
                say( "Launched" );
            }
            send( { { "id", promptId },
                    { "result", QJsonObject{ { "stopReason",
                                               isAllowed ? "end_turn" : "cancelled" } } } } );
        }
    }
    return 0;
}
