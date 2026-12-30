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

#include "startpage.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

#include "dispatch_to.h"
#include "iconloader.h"

namespace {

QToolButton* makeButton( const QString& name, QAction* action )
{
    auto* button = new QToolButton;
    button->setObjectName( name );
    button->setToolButtonStyle( Qt::ToolButtonTextBesideIcon );
    button->setFocusPolicy( Qt::StrongFocus );
    QObject::connect( button, &QToolButton::clicked, action, &QAction::trigger );
    return button;
}

} // namespace

StartPage::StartPage( QAction* openAction, QAction* openUrlAction, QAction* openClipboardAction,
                      QWidget* parent )
    : QWidget( parent )
    , title_( new QLabel )
    , subtitle_( new QLabel )
    , openButton_( makeButton( "openFileButton", openAction ) )
    , openUrlButton_( makeButton( "secondaryButton", openUrlAction ) )
    , openClipboardButton_( makeButton( "secondaryButton", openClipboardAction ) )
    , recentFilesTitle_( new QLabel )
    , recentFiles_( new FileList( "olddata_icon", FileList::Mode::Links ) )
{
    setObjectName( "startPage" );
    setAttribute( Qt::WA_StyledBackground );

    auto titleFont = font();
    titleFont.setPointSizeF( titleFont.pointSizeF() * 1.8 );
    titleFont.setBold( true );
    title_->setFont( titleFont );
    title_->setAlignment( Qt::AlignCenter );
    subtitle_->setObjectName( "subtitle" );
    subtitle_->setAlignment( Qt::AlignCenter );
    subtitle_->setWordWrap( true );

    openButton_->setToolButtonStyle( Qt::ToolButtonTextOnly );

    auto* buttonsLayout = new QHBoxLayout;
    buttonsLayout->setSpacing( 10 );
    buttonsLayout->addStretch();
    buttonsLayout->addWidget( openButton_ );
    buttonsLayout->addWidget( openUrlButton_ );
    buttonsLayout->addWidget( openClipboardButton_ );
    buttonsLayout->addStretch();

    auto* dropZone = new QFrame;
    dropZone->setObjectName( "dropZone" );
    auto* dropLayout = new QVBoxLayout( dropZone );
    dropLayout->setContentsMargins( 24, 40, 24, 40 );
    dropLayout->setSpacing( 8 );
    dropLayout->addWidget( title_ );
    dropLayout->addWidget( subtitle_ );
    dropLayout->addSpacing( 14 );
    dropLayout->addLayout( buttonsLayout );

    auto sectionFont = font();
    sectionFont.setBold( true );
    recentFilesTitle_->setFont( sectionFont );
    recentFilesTitle_->setContentsMargins( 10, 24, 10, 6 );

    auto* content = new QWidget;
    content->setMaximumWidth( 760 );
    auto* contentLayout = new QVBoxLayout( content );
    contentLayout->setContentsMargins( 0, 0, 0, 0 );
    contentLayout->setSpacing( 0 );
    contentLayout->addWidget( dropZone );
    contentLayout->addWidget( recentFilesTitle_ );
    contentLayout->addWidget( recentFiles_ );

    auto* row = new QHBoxLayout;
    row->addStretch( 1 );
    row->addWidget( content, 20 );
    row->addStretch( 1 );

    auto* layout = new QVBoxLayout( this );
    layout->setContentsMargins( 24, 24, 24, 24 );
    layout->addStretch();
    layout->addLayout( row );
    layout->addStretch();

    connect( recentFiles_, &FileList::entryActivated, this,
             [ this ]( int, const QString& path ) { Q_EMIT recentFileActivated( path ); } );

    setRecentFiles( {} );
    loadIcons();
    reTranslateUI();
}

void StartPage::setRecentFiles( const std::vector<FileListEntry>& entries )
{
    recentFiles_->setEntries( entries );
    recentFiles_->setVisible( !entries.empty() );
    recentFilesTitle_->setVisible( !entries.empty() );
}

void StartPage::reTranslateUI()
{
    title_->setText( tr( "Drop a log file here" ) );
    subtitle_->setText( tr( "Plain text, archives and compressed files all open directly." ) );
    openButton_->setText( tr( "Open file" ) );
    openUrlButton_->setText( tr( "Open from URL" ) );
    openClipboardButton_->setText( tr( "Open from clipboard" ) );
    recentFilesTitle_->setText( tr( "Recent files" ) );
}

void StartPage::loadIcons()
{
    IconLoader iconLoader( this );
    openUrlButton_->setIcon( iconLoader.load( "link" ) );
    openClipboardButton_->setIcon( iconLoader.load( "clipboard" ) );
}

void StartPage::changeEvent( QEvent* event )
{
    QWidget::changeEvent( event );
    if ( event->type() == QEvent::StyleChange ) {
        dispatchToObject( [ this ] { loadIcons(); }, this );
    }
}
