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

#include "windowlogtools.h"

#include "crawlerwidget.h"
#include "session.h"
#include "tabbedcrawlerwidget.h"

WindowLogTools::WindowLogTools( const WindowSession& session, TabbedCrawlerWidget& tabs )
    : session_( session )
    , tabs_( tabs )
{
}

CrawlerWidget* WindowLogTools::currentCrawler() const
{
    return qobject_cast<CrawlerWidget*>( tabs_.currentWidget() );
}

std::vector<LogToolsContext::File> WindowLogTools::files() const
{
    std::vector<File> result;
    for ( auto index = 0; index < tabs_.count(); ++index ) {
        if ( const auto* crawler = qobject_cast<CrawlerWidget*>( tabs_.widget( index ) ) ) {
            result.push_back( { session_.getFilename( crawler ), session_.logData( crawler ),
                                index == tabs_.currentIndex() } );
        }
    }
    return result;
}

OptionalLineNumber WindowLogTools::currentLine() const
{
    const auto* crawler = currentCrawler();
    return crawler ? OptionalLineNumber{ crawler->currentLine() } : std::nullopt;
}

QString WindowLogTools::selectedText() const
{
    const auto* crawler = currentCrawler();
    return crawler ? crawler->getSelectedText() : QString{};
}

QString WindowLogTools::searchPattern() const
{
    const auto* crawler = currentCrawler();
    return crawler ? crawler->searchPattern() : QString{};
}

CrawlerWidget* WindowLogTools::activate( const QString& path )
{
    for ( auto index = 0; index < tabs_.count(); ++index ) {
        auto* crawler = qobject_cast<CrawlerWidget*>( tabs_.widget( index ) );
        if ( crawler && session_.getFilename( crawler ) == path ) {
            tabs_.setCurrentIndex( index );
            return crawler;
        }
    }
    return nullptr;
}

void WindowLogTools::showLine( const QString& path, LineNumber line )
{
    if ( auto* crawler = activate( path ) ) {
        crawler->showLine( line );
    }
}

void WindowLogTools::showSearch( const QString& path, const QString& pattern, bool isRegex,
                                 bool matchCase )
{
    if ( auto* crawler = activate( path ) ) {
        crawler->search( pattern, isRegex, matchCase );
    }
}
