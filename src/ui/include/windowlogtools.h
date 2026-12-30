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

#ifndef KLOGG_WINDOWLOGTOOLS_H
#define KLOGG_WINDOWLOGTOOLS_H

#include "logtools.h"

class CrawlerWidget;
class TabbedCrawlerWidget;
class WindowSession;

// Gives the AI assistant access to the files open in a window
class WindowLogTools : public LogToolsContext {
  public:
    WindowLogTools( const WindowSession& session, TabbedCrawlerWidget& tabs );

    std::vector<File> files() const override;
    OptionalLineNumber currentLine() const override;
    QString selectedText() const override;
    QString searchPattern() const override;

    void showLine( const QString& path, LineNumber line ) override;
    void showSearch( const QString& path, const QString& pattern, bool isRegex,
                     bool matchCase ) override;

  private:
    CrawlerWidget* currentCrawler() const;
    CrawlerWidget* activate( const QString& path );

    const WindowSession& session_;
    TabbedCrawlerWidget& tabs_;
};

#endif
