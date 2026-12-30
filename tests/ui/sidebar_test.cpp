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

#include <catch2/catch.hpp>

#include <algorithm>
#include <memory>

#include <QAction>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "test_utils.h"

#include "configuration.h"
#include "filelist.h"
#include "filesidebar.h"
#include "mainwindow.h"
#include "session.h"
#include "styles.h"
#include "tabbedcrawlerwidget.h"

namespace {

QString createLog( const QTemporaryDir& dir, const QString& name )
{
    QFile file( dir.filePath( name ) );
    REQUIRE( file.open( QIODevice::WriteOnly ) );
    file.write( "first line\nsecond line\n" );
    return file.fileName();
}

QStringList names( const FileList* list )
{
    QStringList result;
    for ( auto row = 0; row < list->count(); ++row ) {
        result << list->item( row )->text();
    }
    return result;
}

QPoint rowCenter( const FileList* list, int row )
{
    return list->visualItemRect( list->item( row ) ).center();
}

} // namespace

SCENARIO( "Settings from before the modern styles", "[ui]" )
{
    REQUIRE( StyleManager::migrateStyle( StyleManager::DarkStyleKey )
             == StyleManager::ModernDarkKey );
    REQUIRE( StyleManager::migrateStyle( StyleManager::WindowsKey ) == StyleManager::WindowsKey );
    REQUIRE( StyleManager::availableStyles().contains( StyleManager::defaultPlatformStyle() ) );
}

SCENARIO( "Running an older version does not reset the style", "[ui]" )
{
    QTemporaryDir dir;
    QSettings settings( dir.filePath( "klogg.conf" ), QSettings::IniFormat );

    Configuration saved;
    saved.setStyle( StyleManager::ModernLightKey );
    saved.saveToStorage( settings );

    // Older versions fall back to a style they know and save it
    settings.setValue( "view.style", QString{ StyleManager::DarkStyleKey } );

    Configuration loaded;
    loaded.retrieveFromStorage( settings );
    REQUIRE( loaded.style() == StyleManager::ModernLightKey );

    settings.remove( "view.theme" );
    loaded.retrieveFromStorage( settings );
    REQUIRE( loaded.style() == StyleManager::ModernDarkKey );
}

SCENARIO( "Files are managed from the sidebar", "[ui]" )
{
    Configuration::get().setSidebarVisible( true );

    QTemporaryDir dir;
    auto appSession = std::make_shared<Session>();
    // GCC 8 and 9 crash in LTO when the window is on the stack
    const auto window = std::make_unique<MainWindow>( WindowSession{ appSession, "Sidebar", 0 } );
    auto& mainWindow = *window;
    mainWindow.resize( 1200, 800 );
    mainWindow.show();

    auto* tabs = mainWindow.findChild<TabbedCrawlerWidget*>();
    auto* sidebar = mainWindow.findChild<FileSidebar*>();
    REQUIRE( tabs != nullptr );
    REQUIRE( sidebar != nullptr );
    auto* list = sidebar->openFiles();

    for ( const auto* name : { "a.log", "b.log", "c.log" } ) {
        mainWindow.loadInitialFile( createLog( dir, name ), false );
    }
    REQUIRE( waitUiState( [ & ] { return names( list ) == QStringList{ "a.log", "b.log", "c.log" }; } ) );
    REQUIRE( waitUiState( [ & ] { return list->currentRow() == 2; } ) );
    REQUIRE( tabs->tabBar()->isHidden() );
    QTest::qWait( 100 );

    WHEN( "Clicking on a file" )
    {
        QTest::mouseClick( list->viewport(), Qt::LeftButton, {}, rowCenter( list, 0 ) );
        THEN( "It is shown" )
        {
            REQUIRE( tabs->currentIndex() == 0 );
            REQUIRE( waitUiState( [ & ] { return list->currentRow() == 0; } ) );
        }
    }

    WHEN( "Clicking on the close button of a file" )
    {
        const auto rect = list->visualItemRect( list->item( 1 ) );
        QTest::mouseClick( list->viewport(), Qt::LeftButton, {},
                           { rect.right() - 10, rect.center().y() } );
        THEN( "Only this file is closed" )
        {
            REQUIRE( waitUiState(
                [ & ] { return names( list ) == QStringList{ "a.log", "c.log" }; } ) );
            REQUIRE( tabs->count() == 2 );
        }
    }

    WHEN( "Middle clicking on a file" )
    {
        QTest::mouseClick( list->viewport(), Qt::MiddleButton, {}, rowCenter( list, 0 ) );
        THEN( "It is closed" )
        {
            REQUIRE( waitUiState(
                [ & ] { return names( list ) == QStringList{ "b.log", "c.log" }; } ) );
        }
    }

    WHEN( "Moving a file" )
    {
        Q_EMIT list->moveRequested( 0, 2 );
        THEN( "The tabs, which are saved in the session, follow" )
        {
            REQUIRE( waitUiState(
                [ & ] { return names( list ) == QStringList{ "b.log", "c.log", "a.log" }; } ) );
            REQUIRE( tabs->tabBar()->tabText( 2 ) == "a.log" );
            REQUIRE( tabs->currentIndex() == 1 );
        }
    }

    WHEN( "Hiding the sidebar" )
    {
        auto actions = mainWindow.findChildren<QAction*>();
        const auto toggle = std::find_if( actions.begin(), actions.end(), []( const auto* action ) {
            return action->text() == "Show &sidebar";
        } );
        REQUIRE( toggle != actions.end() );
        ( *toggle )->trigger();
        THEN( "The tabs are back" )
        {
            REQUIRE( sidebar->isHidden() );
            REQUIRE( !tabs->tabBar()->isHidden() );
        }
        ( *toggle )->trigger();
    }

    mainWindow.close();
}
