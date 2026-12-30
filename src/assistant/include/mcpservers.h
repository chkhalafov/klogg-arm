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

#ifndef KLOGG_MCPSERVERS_H
#define KLOGG_MCPSERVERS_H

#include <QJsonArray>
#include <QProcessEnvironment>
#include <QString>

// MCP servers of the user, in the "mcpServers" JSON format which other
// applications and the documentation of most servers use.
struct McpServers {
    // As the Agent Client Protocol expects them
    QJsonArray servers;
    // Not empty when the text is not valid
    QString error;

    static McpServers parse( const QString& json, const QProcessEnvironment& environment );
};

// Name of the server with the log tools of klogg
constexpr const char* LogToolsServerName = "klogg";

#endif
