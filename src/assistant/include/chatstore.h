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

#ifndef KLOGG_CHATSTORE_H
#define KLOGG_CHATSTORE_H

#include <vector>

#include <QDateTime>
#include <QString>
#include <QStringList>

struct Chat {
    enum class Author { User, Assistant, Tool };
    struct Message {
        Author author;
        QString text;
    };

    // Empty for a chat which is not saved yet
    QString id;
    QString title;
    QDateTime updatedAt;
    // Who has answered last, and its id for the chat. Only this session knows all of it.
    QString agent;
    QString session;
    // From before the chat went on with another agent
    QStringList earlierSessions;
    std::vector<Message> messages;
};

// Keeps the chats apart from the agents, so that one can go on with another agent
class ChatStore {
  public:
    // Removed chats have no messages
    static std::vector<Chat> readAll();
    static Chat read( const QString& id );
    // Gives a new chat its id. Returns false if the chat cannot be saved.
    static bool write( Chat& chat );
    // Remembers the ids of the sessions, because not every agent can delete them
    static void remove( Chat chat );
};

#endif
