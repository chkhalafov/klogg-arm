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

#ifndef KLOGG_LOGTOOLS_H
#define KLOGG_LOGTOOLS_H

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include "linetypes.h"

class AbstractLogData;

// What the log tools need from a window of klogg. Called in the main thread only.
class LogToolsContext {
  public:
    struct File {
        QString path;
        std::shared_ptr<AbstractLogData> data;
        bool isCurrent = false;
    };

    virtual ~LogToolsContext() = default;

    virtual std::vector<File> files() const = 0;
    virtual OptionalLineNumber currentLine() const = 0;
    virtual QString selectedText() const = 0;
    virtual QString searchPattern() const = 0;

    virtual void showLine( const QString& path, LineNumber line ) = 0;
    virtual void showSearch( const QString& path, const QString& pattern, bool isRegex,
                             bool matchCase ) = 0;
};

// Tools for the AI agent: they look into the open logs, but cannot change them.
class LogTools {
  public:
    struct Result {
        QString text;
        bool isError = false;
    };
    // Reads the log, possibly for a long time, so it is meant for another thread
    using Task = std::function<Result( const std::atomic_bool& isCancelled )>;

    explicit LogTools( LogToolsContext& context );

    // Descriptions of the tools in the format of MCP
    static QJsonArray descriptions();

    // Prepares a call, in the main thread
    Task prepare( const QString& tool, const QJsonObject& arguments ) const;

  private:
    LogToolsContext& context_;
};

#endif
