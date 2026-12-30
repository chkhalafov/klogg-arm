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

#ifndef KLOGG_LOGTOOLSSERVER_H
#define KLOGG_LOGTOOLSSERVER_H

#include <atomic>
#include <memory>

#include <QJsonObject>
#include <QObject>

#include "logtools.h"

class QLocalServer;
class QLocalSocket;

// MCP server with the log tools. Listens on a local socket which only this user
// can open; agents reach it through the MCP bridge.
class LogToolsServer : public QObject {
    Q_OBJECT

  public:
    explicit LogToolsServer( LogToolsContext& context, QObject* parent = nullptr );
    ~LogToolsServer() override;

    // Empty when the server could not start
    // Only while there is an agent. This is a local socket of the user, not a network port.
    void start();
    void stop();

    QString socketName() const;

    // Description of the server for the agent. Empty when the server could not start.
    QJsonObject description() const;

  private:
    void handleMessage( QLocalSocket* socket, const QJsonObject& message );

    LogTools tools_;
    QLocalServer* server_;
    std::shared_ptr<std::atomic_bool> isCancelled_;
};

#endif
