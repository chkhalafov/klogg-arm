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

#ifndef KLOGG_ASSISTANTHISTORY_H
#define KLOGG_ASSISTANTHISTORY_H

#include <QJsonArray>
#include <QScrollArea>

class QVBoxLayout;

// Earlier chats, as the agent remembers them
class AssistantHistory : public QScrollArea {
    Q_OBJECT

  public:
    explicit AssistantHistory( QWidget* parent = nullptr );

    // Sessions in the format of the Agent Client Protocol
    void setSessions( const QJsonArray& sessions, bool canDelete );
    int count() const;

  Q_SIGNALS:
    void picked( const QString& id );
    void deletionRequested( const QString& id );

  private:
    QVBoxLayout* layout_;
    int count_ = 0;
};

#endif
