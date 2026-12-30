/*
 * Copyright (C) 2021 Anton Filimonov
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

#include <QDesktopServices>
#include <QMessageBox>
#include <QUrl>
#include <QUrlQuery>

#include "klogg_version.h"

#include "issuereporter.h"

static constexpr auto BugTemplate = "#### What did you do?\n\n\n"
                                    "#### What did you expect to see?\n\n\n"
                                    "#### What did you see instead?\n\n\n"
                                    "> Klogg version %1\n";

static constexpr auto AskUserAction
    = "Ooops! Something unexpected happened. Create issue on Github?";

void IssueReporter::askUserAndReportIssue( const QString& information )
{
    if ( QMessageBox::Yes
         == QMessageBox::question( nullptr, "Klogg",
                                   QString( "%1\n\n%2" ).arg( AskUserAction, information ),
                                   QMessageBox::Yes, QMessageBox::No ) ) {
        IssueReporter::reportIssue();
    }
}

void IssueReporter::reportIssue()
{
    // Nothing about the computer or the error, which may contain names of files.
    // The user decides in the browser what to write.
    QUrlQuery query;
    query.addQueryItem( "body", QString( BugTemplate ).arg( kloggVersion() ) );

    QUrl url( "https://github.com/variar/klogg/issues/new" );
    url.setQuery( query );
    QDesktopServices::openUrl( url );
}
