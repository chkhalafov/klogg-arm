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

#include "chatstore.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace {

constexpr int MaxTitleLength = 200;

QDir folder()
{
    return QDir( QStandardPaths::writableLocation( QStandardPaths::AppLocalDataLocation )
                 + "/chats" );
}

QString fileName( const QString& id )
{
    return folder().filePath( id + ".json" );
}

QString toText( Chat::Author author )
{
    switch ( author ) {
    case Chat::Author::User:
        return "user";
    case Chat::Author::Tool:
        return "tool";
    case Chat::Author::Assistant:
        break;
    }
    return "assistant";
}

Chat::Author toAuthor( const QString& text )
{
    return text == QLatin1String( "user" )   ? Chat::Author::User
           : text == QLatin1String( "tool" ) ? Chat::Author::Tool
                                             : Chat::Author::Assistant;
}

} // namespace

std::vector<Chat> ChatStore::readAll()
{
    std::vector<Chat> chats;
    for ( const auto& name : folder().entryList( { "*.json" }, QDir::Files ) ) {
        auto chat = read( name.left( name.size() - 5 ) );
        if ( !chat.id.isEmpty() ) {
            chats.push_back( std::move( chat ) );
        }
    }
    return chats;
}

Chat ChatStore::read( const QString& id )
{
    QFile file( fileName( id ) );
    if ( id.isEmpty() || id.contains( '/' ) || id.contains( '\\' )
         || !file.open( QIODevice::ReadOnly ) ) {
        return {};
    }
    const auto json = QJsonDocument::fromJson( file.readAll() ).object();
    if ( json.isEmpty() ) {
        return {};
    }

    Chat chat;
    chat.id = id;
    chat.title = json.value( "title" ).toString();
    chat.updatedAt = QDateTime::fromString( json.value( "updatedAt" ).toString(), Qt::ISODate );
    chat.agent = json.value( "agent" ).toString();
    chat.session = json.value( "session" ).toString();
    for ( const auto& session : json.value( "earlierSessions" ).toArray() ) {
        chat.earlierSessions << session.toString();
    }
    for ( const auto& value : json.value( "messages" ).toArray() ) {
        const auto message = value.toObject();
        chat.messages.push_back( { toAuthor( message.value( "author" ).toString() ),
                                   message.value( "text" ).toString() } );
    }
    return chat;
}

bool ChatStore::write( Chat& chat )
{
    if ( chat.id.isEmpty() ) {
        chat.id = QUuid::createUuid().toString( QUuid::WithoutBraces );
    }
    chat.updatedAt = QDateTime::currentDateTimeUtc();

    QJsonArray messages;
    for ( const auto& message : chat.messages ) {
        if ( chat.title.isEmpty() && message.author == Chat::Author::User ) {
            chat.title = message.text.simplified().left( MaxTitleLength );
        }
        messages.append( QJsonObject{ { "author", toText( message.author ) },
                                      { "text", message.text } } );
    }

    folder().mkpath( "." );
    QSaveFile file( fileName( chat.id ) );
    if ( !file.open( QIODevice::WriteOnly ) ) {
        return false;
    }
    // Chats quote the logs
    file.setPermissions( QFile::ReadOwner | QFile::WriteOwner );
    file.write( QJsonDocument( QJsonObject{ { "title", chat.title },
                                            { "updatedAt",
                                              chat.updatedAt.toString( Qt::ISODate ) },
                                            { "agent", chat.agent },
                                            { "session", chat.session },
                                            { "earlierSessions",
                                              QJsonArray::fromStringList( chat.earlierSessions ) },
                                            { "messages", messages } } )
                    .toJson( QJsonDocument::Compact ) );
    return file.commit();
}

void ChatStore::remove( Chat chat )
{
    chat.title.clear();
    chat.messages.clear();
    write( chat );
}
