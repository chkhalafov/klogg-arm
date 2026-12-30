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

#include "filesidebar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include "dispatch_to.h"
#include "iconloader.h"

namespace {

QLabel* addSection( QVBoxLayout* layout, FileList* list )
{
    auto* title = new QLabel;
    title->setObjectName( "sectionTitle" );
    title->setContentsMargins( 10, 12, 10, 4 );
    layout->addWidget( title );
    layout->addWidget( list );
    return title;
}

} // namespace

FileSidebar::FileSidebar( QAction* toggleAction, QAction* openAction, QMenu* highlightersMenu,
                          QWidget* parent )
    : QFrame( parent )
    , openFiles_( new FileList( "olddata_icon", FileList::Mode::OpenFiles ) )
    , favorites_( new FileList( "icons8-star", FileList::Mode::Links ) )
    , recentFiles_( new FileList( "clock", FileList::Mode::Links ) )
{
    setObjectName( "fileSidebar" );
    setMinimumWidth( 170 );
    setBackgroundRole( QPalette::AlternateBase );
    setAutoFillBackground( true );

    auto* buttonsLayout = new QHBoxLayout;
    buttonsLayout->setContentsMargins( 10, 9, 10, 0 );
    for ( auto* action : { toggleAction, openAction } ) {
        auto* button = new QToolButton;
        button->setDefaultAction( action );
        button->setFocusPolicy( Qt::TabFocus );
        buttonsLayout->addWidget( button );
        if ( action == toggleAction ) {
            button->setObjectName( "toggleButton" );
            buttonsLayout->addStretch();
        }
    }

    auto* sections = new QWidget;
    sections->setObjectName( "sidebarSections" );
    auto* sectionsLayout = new QVBoxLayout( sections );
    sectionsLayout->setContentsMargins( 10, 0, 10, 10 );
    sectionsLayout->setSpacing( 0 );

    openFilesTitle_ = addSection( sectionsLayout, openFiles_ );
    noOpenFiles_ = new QLabel;
    noOpenFiles_->setObjectName( "emptyHint" );
    noOpenFiles_->setContentsMargins( 10, 4, 10, 4 );
    sectionsLayout->addWidget( noOpenFiles_ );
    favoritesTitle_ = addSection( sectionsLayout, favorites_ );
    recentFilesTitle_ = addSection( sectionsLayout, recentFiles_ );
    sectionsLayout->addStretch();

    auto* scrollArea = new QScrollArea;
    scrollArea->setFrameShape( QFrame::NoFrame );
    scrollArea->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    scrollArea->setWidgetResizable( true );
    scrollArea->setFocusPolicy( Qt::NoFocus );
    scrollArea->setWidget( sections );
    scrollArea->viewport()->setAutoFillBackground( false );
    sections->setAutoFillBackground( false );

    highlightersButton_ = new QToolButton;
    highlightersButton_->setObjectName( "highlightersButton" );
    highlightersButton_->setMenu( highlightersMenu );
    highlightersButton_->setPopupMode( QToolButton::InstantPopup );
    highlightersButton_->setToolButtonStyle( Qt::ToolButtonTextBesideIcon );
    highlightersButton_->setFocusPolicy( Qt::TabFocus );
    highlightersButton_->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Fixed );

    auto* highlightersLayout = new QHBoxLayout;
    highlightersLayout->setContentsMargins( 10, 6, 10, 8 );
    highlightersLayout->addWidget( highlightersButton_ );

    auto* layout = new QVBoxLayout( this );
    layout->setContentsMargins( 0, 0, 0, 0 );
    layout->setSpacing( 0 );
    layout->addLayout( buttonsLayout );
    layout->addWidget( scrollArea, 1 );
    layout->addLayout( highlightersLayout );

    connect( favorites_, &FileList::entryActivated, this,
             [ this ]( int, const QString& path ) { Q_EMIT favoriteActivated( path ); } );
    connect( recentFiles_, &FileList::entryActivated, this,
             [ this ]( int, const QString& path ) { Q_EMIT recentFileActivated( path ); } );

    setOpenFiles( {}, -1 );
    setFavorites( {} );
    setRecentFiles( {} );
    loadIcons();
    reTranslateUI();
}

void FileSidebar::setOpenFiles( const std::vector<FileListEntry>& entries, int currentRow )
{
    openFiles_->setEntries( entries, currentRow );
    openFiles_->setVisible( !entries.empty() );
    noOpenFiles_->setVisible( entries.empty() );
}

void FileSidebar::setFavorites( const std::vector<FileListEntry>& entries )
{
    favorites_->setEntries( entries );
    favorites_->setVisible( !entries.empty() );
    favoritesTitle_->setVisible( !entries.empty() );
}

void FileSidebar::setRecentFiles( const std::vector<FileListEntry>& entries )
{
    recentFiles_->setEntries( entries );
    recentFiles_->setVisible( !entries.empty() );
    recentFilesTitle_->setVisible( !entries.empty() );
}

void FileSidebar::setActiveHighlighters( const QStringList& names )
{
    activeHighlighters_ = names;

    auto text = tr( "Highlighters: %1" )
                    .arg( names.isEmpty() ? tr( "None" ) : names.join( QLatin1String( ", " ) ) );
    highlightersButton_->setToolTip( text );
    highlightersButton_->setText( text.replace( '&', "&&" ) );
}

void FileSidebar::reTranslateUI()
{
    openFilesTitle_->setText( tr( "Open files" ) );
    noOpenFiles_->setText( tr( "Nothing open yet" ) );
    favoritesTitle_->setText( tr( "Favorites" ) );
    recentFilesTitle_->setText( tr( "Recent" ) );
    setActiveHighlighters( activeHighlighters_ );
}

void FileSidebar::loadIcons()
{
    highlightersButton_->setIcon( IconLoader( this ).load( "pen" ) );
}

void FileSidebar::changeEvent( QEvent* event )
{
    QFrame::changeEvent( event );
    if ( event->type() == QEvent::StyleChange ) {
        dispatchToObject( [ this ] { loadIcons(); }, this );
    }
}
