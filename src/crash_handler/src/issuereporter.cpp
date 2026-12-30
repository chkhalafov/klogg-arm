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
#include <QSysInfo>
#include <QThreadPool>
#include <QUrl>
#include <QUrlQuery>
#include <tbb/version.h>

#include "klogg_version.h"

#include "issuereporter.h"

static constexpr auto BugTemplate = "#### What did you do?\n\n\n"
                                    "#### What did you expect to see?\n\n\n"
                                    "#### What did you see instead?\n\n\n"
                                    "-------------------------\n"
                                    "> Klogg version %1 (built on %2 from commit %3) [built for %4]\n"
                                    "> running on %5 (%6/%7) [%8], concurrency %9\n";

static constexpr auto LibraryVersions = "> Qt %1, tbb %2";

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
    // The user sees this in the browser and can change it before sending. The error is
    // left out, because it may contain names of files.
    const auto concurrency = QThreadPool::globalInstance()->maxThreadCount();
    const auto body
        = QString( BugTemplate )
              .arg( kloggVersion(), kloggBuildDate(), kloggCommit(), QSysInfo::buildAbi(),
                    QSysInfo::prettyProductName(), QSysInfo::kernelType(),
                    QSysInfo::kernelVersion(), QSysInfo::currentCpuArchitecture(),
                    QString::number( concurrency ) )
          + QString( LibraryVersions ).arg( qVersion(), TBB_runtime_version() );

    QUrlQuery query;
    query.addQueryItem( "body", body );

    QUrl url( "https://github.com/chkhalafov/klogg-arm/issues/new" );
    url.setQuery( query );
    QDesktopServices::openUrl( url );
}
