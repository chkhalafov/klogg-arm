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

#include "logtools.h"

#include <algorithm>
#include <optional>

#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>

#include "abstractlogdata.h"
#include "regularexpression.h"

namespace {

constexpr int MaxLines = 500;
constexpr int DefaultSearchResults = 50;
constexpr int MaxLineLength = 2000;
constexpr int MaxTextLength = 100000;

LogTools::Task done( const QString& text, bool isError = false )
{
    return [ result = LogTools::Result{ text, isError } ]( const auto& ) { return result; };
}

// Appends a line with its number. Returns false when there is no room left.
bool appendLine( QString& text, uint64_t index, QString line )
{
    if ( line.size() > MaxLineLength ) {
        line.truncate( MaxLineLength );
        line.append( " [cut]" );
    }
    if ( text.size() + line.size() > MaxTextLength ) {
        return false;
    }
    text.append( QString::number( index + 1 ) ).append( ": " ).append( line ).append( '\n' );
    return true;
}

LogTools::Task readLines( std::shared_ptr<AbstractLogData> data, uint64_t start, uint64_t count )
{
    return [ data = std::move( data ), start, count ]( const auto& ) -> LogTools::Result {
        const auto total = data->getNbLine().get();
        if ( start >= total ) {
            return { QString( "The file has only %1 lines." ).arg( total ), true };
        }

        const auto last = std::min( total, start + count );
        const auto lines
            = data->getLines( LineNumber( start ), LinesCount( last - start ) );
        QString text;
        auto index = start;
        for ( const auto& line : lines ) {
            if ( !appendLine( text, index, line ) ) {
                text.append( QString( "[too long, continue from line %1]\n" ).arg( index + 1 ) );
                break;
            }
            ++index;
        }
        return { text };
    };
}

struct SearchRequest {
    QString pattern;
    bool isRegex;
    bool matchCase;
    uint64_t start;
    int maxResults;
};

LogTools::Task searchLines( std::shared_ptr<AbstractLogData> data, const SearchRequest& request )
{
    return [ data = std::move( data ), request ]( const auto& isCancelled ) -> LogTools::Result {
        const RegularExpression expression( RegularExpressionPattern(
            request.pattern, request.matchCase, false, false, !request.isRegex ) );
        if ( !expression.isValid() ) {
            return { "Invalid pattern: " + expression.errorString(), true };
        }
        const auto matcher = expression.createMatcher();

        constexpr uint64_t ChunkSize = 5000;
        const auto total = data->getNbLine().get();
        QString text;
        uint64_t matches = 0;
        auto shown = 0;
        auto isFull = false;
        for ( auto first = request.start; first < total; first += ChunkSize ) {
            if ( isCancelled ) {
                return { "Cancelled", true };
            }
            const auto lines = data->getLines(
                LineNumber( first ), LinesCount( std::min( ChunkSize, total - first ) ) );
            auto index = first;
            for ( const auto& line : lines ) {
                const auto utf8 = line.toUtf8();
                if ( matcher->hasMatch(
                         { utf8.constData(), static_cast<size_t>( utf8.size() ) } ) ) {
                    ++matches;
                    isFull = isFull || shown >= request.maxResults;
                    if ( !isFull ) {
                        if ( appendLine( text, index, line ) ) {
                            ++shown;
                        }
                        else {
                            isFull = true;
                        }
                    }
                }
                ++index;
            }
        }
        return { QString( "%1 matching lines, showing the first %2.\n" ).arg( matches ).arg( shown )
                 + text };
    };
}

QJsonObject tool( const char* name, const char* description, const QJsonObject& properties,
                  const QJsonArray& required, bool isReadOnly = true )
{
    return { { "name", name },
             { "description", description },
             { "inputSchema", QJsonObject{ { "type", "object" },
                                           { "properties", properties },
                                           { "required", required } } },
             { "annotations", QJsonObject{ { "readOnlyHint", isReadOnly },
                                           { "destructiveHint", false },
                                           { "openWorldHint", false } } } };
}

QJsonObject property( const char* type, const char* description )
{
    return { { "type", type }, { "description", description } };
}


// The home folder contains the name of the user. Shells understand the short form too.
QString shortPath( const QString& path )
{
    const auto home = QDir::homePath() + '/';
    return path.startsWith( home ) ? "~/" + path.mid( home.size() ) : path;
}
} // namespace

LogTools::LogTools( LogToolsContext& context )
    : context_( context )
{
}

QJsonArray LogTools::descriptions()
{
    const auto file = property( "string", "Path of an open file. The current file by default." );
    const auto pattern = property( "string", "Text or regular expression to look for." );
    const auto isRegex
        = property( "boolean", "The pattern is a regular expression. False by default." );
    const auto matchCase = property( "boolean", "Match upper and lower case. False by default." );

    return {
        tool( "get_context",
              "Lists the log files open in klogg with their number of lines, and tells which file "
              "and line the user is looking at, the selected text and the current search.",
              {}, {} ),
        tool( "read_lines", "Reads lines of an open log file. Lines are numbered from 1.",
              { { "file", file },
                { "start", property( "integer", "First line to read." ) },
                { "count", property( "integer", "Number of lines, 100 by default, at most 500." ) } },
              { "start" } ),
        tool( "search",
              "Finds lines of an open log file. Returns the total number of matches and the first "
              "matching lines. Fast even in very large files.",
              { { "file", file },
                { "pattern", pattern },
                { "regex", isRegex },
                { "match_case", matchCase },
                { "start", property( "integer", "Line to start from, 1 by default." ) },
                { "max_results",
                  property( "integer", "Lines to return, 50 by default, at most 500." ) } },
              { "pattern" } ),
        tool( "show_line", "Scrolls the view of the user to a line of an open log file.",
              { { "file", file }, { "line", property( "integer", "Line to show." ) } },
              { "line" }, false ),
        tool( "show_search",
              "Runs a search in the window of the user, so that they see all matching lines.",
              { { "file", file },
                { "pattern", pattern },
                { "regex", isRegex },
                { "match_case", matchCase } },
              { "pattern" }, false ),
    };
}

LogTools::Task LogTools::prepare( const QString& name, const QJsonObject& arguments ) const
{
    const auto files = context_.files();

    if ( name == QLatin1String( "get_context" ) ) {
        QJsonArray openFiles;
        for ( const auto& file : files ) {
            openFiles.append(
                QJsonObject{ { "path", shortPath( file.path ) },
                             { "lines", static_cast<double>( file.data->getNbLine().get() ) },
                             { "current", file.isCurrent } } );
        }
        QJsonObject result{ { "files", openFiles },
                            { "selected_text", context_.selectedText().left( MaxTextLength ) },
                            { "search", context_.searchPattern() } };
        if ( const auto line = context_.currentLine() ) {
            result.insert( "current_line", static_cast<double>( line->get() + 1 ) );
        }
        return done( QJsonDocument( result ).toJson( QJsonDocument::Compact ) );
    }

    const auto path = arguments.value( "file" ).toString();
    const auto file = std::find_if( files.begin(), files.end(), [ &path ]( const auto& candidate ) {
        return path.isEmpty() ? candidate.isCurrent : candidate.path == path || shortPath( candidate.path ) == path;
    } );
    if ( file == files.end() ) {
        return done( "This file is not open in klogg. Use get_context to list the open files.",
                     true );
    }

    // From 1 for people and models, from 0 inside
    const auto lineIndex = []( const QJsonValue& value ) {
        return static_cast<uint64_t>( std::max( 1.0, value.toDouble( 1 ) ) ) - 1;
    };
    const auto isRegex = arguments.value( "regex" ).toBool();
    const auto matchCase = arguments.value( "match_case" ).toBool();
    const auto pattern = arguments.value( "pattern" ).toString();

    if ( name == QLatin1String( "read_lines" ) ) {
        const auto count = std::clamp( arguments.value( "count" ).toInt( 100 ), 1, MaxLines );
        return readLines( file->data, lineIndex( arguments.value( "start" ) ),
                          static_cast<uint64_t>( count ) );
    }

    if ( name == QLatin1String( "show_line" ) ) {
        const auto line = lineIndex( arguments.value( "line" ) );
        if ( line >= file->data->getNbLine().get() ) {
            return done( "There is no such line.", true );
        }
        context_.showLine( file->path, LineNumber( line ) );
        return done( "Done" );
    }

    if ( name == QLatin1String( "search" ) || name == QLatin1String( "show_search" ) ) {
        if ( pattern.isEmpty() ) {
            return done( "The pattern is empty.", true );
        }
        if ( name == QLatin1String( "show_search" ) ) {
            context_.showSearch( file->path, pattern, isRegex, matchCase );
            return done( "Done" );
        }
        const auto maxResults = std::clamp(
            arguments.value( "max_results" ).toInt( DefaultSearchResults ), 1, MaxLines );
        return searchLines( file->data, { pattern, isRegex, matchCase,
                                          lineIndex( arguments.value( "start" ) ), maxResults } );
    }

    return done( "Unknown tool: " + name, true );
}
