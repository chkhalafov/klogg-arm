/*
 * Copyright (C) 2009, 2010 Nicolas Bonnefon and other contributors
 *
 * This file is part of glogg.
 *
 * glogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * glogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with glogg.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Copyright (C) 2019 Anton Filimonov and other contributors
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

#include <QColorDialog>
#include <QFontDatabase>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTimer>

#include <utility>

#include "highlighterset.h"
#include "highlightersetedit.h"

#include "containers.h"
#include "dispatch_to.h"
#include "iconloader.h"
#include "log.h"
#include "theme.h"

namespace {
static constexpr QLatin1String DEFAULT_PATTERN = QLatin1String( "New Highlighter", 15 );
static constexpr bool DEFAULT_IGNORE_CASE = false;
static constexpr bool DEFAULT_ONLY_MATCH = false;

static const QColor DEFAULT_FORE_COLOUR( "#000000" );
static const QColor DEFAULT_BACK_COLOUR( "#FFFFFF" );

constexpr int OnlyMatchRole = Qt::UserRole;

void updateItem( QListWidgetItem* item, const Highlighter& highlighter )
{
    item->setText( highlighter.pattern() );
    item->setForeground( QBrush( highlighter.foreColor() ) );
    item->setBackground( QBrush( highlighter.backColor() ) );
    item->setData( OnlyMatchRole, highlighter.highlightOnlyMatch() );
}

// Shows the pattern, what it applies to, and a sample of its colors
class HighlighterDelegate : public QStyledItemDelegate {
    Q_DECLARE_TR_FUNCTIONS( HighlighterDelegate )

  public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint( const QStyleOptionViewItem& option, const QModelIndex& index ) const override
    {
        return { QStyledItemDelegate::sizeHint( option, index ).width(),
                 option.fontMetrics.height() + 16 };
    }

    void paint( QPainter* painter, const QStyleOptionViewItem& option,
                const QModelIndex& index ) const override
    {
        const auto& colors = ThemeColors::current();
        const auto sample = tr( "Sample" );
        const auto scope
            = index.data( OnlyMatchRole ).toBool() ? tr( "Match only" ) : tr( "Whole line" );
        const auto& metrics = option.fontMetrics;

        painter->save();
        painter->setRenderHint( QPainter::Antialiasing );
        if ( option.state.testFlag( QStyle::State_Selected ) ) {
            painter->fillRect( option.rect, colors.accentSoft );
        }

        auto content = option.rect.adjusted( 12, 0, -10, 0 );

        QRect sampleRect( 0, 0, metrics.horizontalAdvance( sample ) + 18, metrics.height() + 4 );
        sampleRect.moveCenter( content.center() );
        sampleRect.moveRight( content.right() );
        painter->setPen( colors.line );
        painter->setBrush( qvariant_cast<QBrush>( index.data( Qt::BackgroundRole ) ) );
        painter->drawRoundedRect( QRectF( sampleRect ).adjusted( 0.5, 0.5, -0.5, -0.5 ), 5, 5 );
        painter->setFont( option.font );
        painter->setPen( qvariant_cast<QBrush>( index.data( Qt::ForegroundRole ) ).color() );
        painter->drawText( sampleRect, Qt::AlignCenter, sample );
        content.setRight( sampleRect.left() - 14 );

        const auto scopeWidth = std::max( metrics.horizontalAdvance( tr( "Match only" ) ),
                                          metrics.horizontalAdvance( tr( "Whole line" ) ) );
        painter->setPen( colors.mutedText );
        painter->drawText( QRect( content.right() - scopeWidth, content.top(), scopeWidth + 1,
                                  content.height() ),
                           Qt::AlignLeft | Qt::AlignVCenter, scope );
        content.setRight( content.right() - scopeWidth - 14 );

        const auto patternFont = QFontDatabase::systemFont( QFontDatabase::FixedFont );
        painter->setFont( patternFont );
        painter->setPen( colors.text );
        painter->drawText( content, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                           QFontMetrics( patternFont )
                               .elidedText( index.data().toString(), Qt::ElideRight,
                                            content.width() ) );
        painter->restore();
    }
};
} // namespace

// Construct the box, including a copy of the global highlighterSet
// to handle ok/cancel/apply
HighlighterSetEdit::HighlighterSetEdit( QWidget* parent )
    : QWidget( parent )
{
    setupUi( this );

    highlighterEdit_
        = new HighlighterEdit( Highlighter{ "", DEFAULT_IGNORE_CASE, DEFAULT_ONLY_MATCH,
                                            DEFAULT_FORE_COLOUR, DEFAULT_BACK_COLOUR },
                               this );
    highlighterEdit_->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Expanding );
    highlighterLayout->addWidget( highlighterEdit_ );

    highlighterListWidget->setItemDelegate( new HighlighterDelegate( this ) );

    connect( nameEdit, &QLineEdit::textEdited, this, &HighlighterSetEdit::setName );

    connect( addHighlighterButton, &QToolButton::clicked, this,
             &HighlighterSetEdit::addHighlighter );
    connect( removeHighlighterButton, &QToolButton::clicked, this,
             &HighlighterSetEdit::removeHighlighter );

    connect( upHighlighterButton, &QToolButton::clicked, this,
             &HighlighterSetEdit::moveHighlighterUp );
    connect( downHighlighterButton, &QToolButton::clicked, this,
             &HighlighterSetEdit::moveHighlighterDown );

    // No highlighter selected by default
    selectedRow_ = -1;

    connect( highlighterListWidget, &QListWidget::itemSelectionChanged, this,
             &HighlighterSetEdit::updatePropertyFields );

    connect( highlighterEdit_, &HighlighterEdit::changed, this,
             &HighlighterSetEdit::updateHighlighterProperties );

    dispatchToMainThread( [ this ] {
        IconLoader iconLoader( this );

        addHighlighterButton->setIcon( iconLoader.load( "icons8-plus-16" ) );
        removeHighlighterButton->setIcon( iconLoader.load( "icons8-minus-16" ) );
        upHighlighterButton->setIcon( iconLoader.load( "icons8-up-16" ) );
        downHighlighterButton->setIcon( iconLoader.load( "icons8-down-arrow-16" ) );
    } );

    reset();
}

void HighlighterSetEdit::reset()
{
    addHighlighterButton->setEnabled( false );
    removeHighlighterButton->setEnabled( false );
    upHighlighterButton->setEnabled( false );
    downHighlighterButton->setEnabled( false );

    nameEdit->clear();
    nameEdit->setEnabled(false);
    highlighterListWidget->clear();

    highlighterEdit_->reset();
}

HighlighterSet HighlighterSetEdit::highlighters() const
{
    return highlighterSet_;
}

void HighlighterSetEdit::setHighlighters( HighlighterSet set )
{
    highlighterSet_ = std::move( set );
    populateHighlighterList();

    if ( !highlighterSet_.highlighterList_.empty() ) {
        setCurrentRow( 0 );
    }

    nameEdit->setEnabled(true);
    nameEdit->setText( highlighterSet_.name() );
    addHighlighterButton->setEnabled(true);
}

void HighlighterSetEdit::setName( const QString& name )
{
    highlighterSet_.name_ = name;
    Q_EMIT changed();
}

void HighlighterSetEdit::addHighlighter()
{
    LOG_DEBUG << "addHighlighter()";

    highlighterSet_.highlighterList_.append( Highlighter( DEFAULT_PATTERN, DEFAULT_IGNORE_CASE,
                                                          DEFAULT_ONLY_MATCH, DEFAULT_FORE_COLOUR,
                                                          DEFAULT_BACK_COLOUR ) );

    // Add and select the newly created highlighter
    auto* newItem = new QListWidgetItem();
    updateItem( newItem, highlighterSet_.highlighterList_.back() );
    highlighterListWidget->addItem( newItem );

    setCurrentRow( highlighterListWidget->count() - 1 );

    Q_EMIT changed();
}

void HighlighterSetEdit::removeHighlighter()
{
    int index = highlighterListWidget->currentRow();
    LOG_DEBUG << "removeHighlighter() index " << index;

    if ( index >= 0 ) {
        setCurrentRow( -1 );
        highlighterSet_.highlighterList_.removeAt( index );

        dispatchToMainThread( [ this, index ] {
            delete highlighterListWidget->takeItem( index );

            int count = highlighterListWidget->count();
            if ( index < count ) {
                // Select the new item at the same index
                setCurrentRow( index );
            }
            else {
                // or the previous index if it is at the end
                setCurrentRow( count - 1 );
            }
        } );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::moveHighlighterUp()
{
    int index = highlighterListWidget->currentRow();
    LOG_DEBUG << "moveHighlighterUp() index " << index;

    if ( index > 0 ) {
        highlighterSet_.highlighterList_.move( index, index - 1 );

        dispatchToMainThread( [ this, index ] {
            QListWidgetItem* item = highlighterListWidget->takeItem( index );
            highlighterListWidget->insertItem( index - 1, item );

            setCurrentRow( index - 1 );
        } );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::moveHighlighterDown()
{
    int index = highlighterListWidget->currentRow();
    LOG_DEBUG << "moveHighlighterDown() index " << index;

    if ( ( index >= 0 ) && ( index < ( highlighterListWidget->count() - 1 ) ) ) {
        highlighterSet_.highlighterList_.move( index, index + 1 );

        dispatchToMainThread( [ this, index ] {
            QListWidgetItem* item = highlighterListWidget->takeItem( index );
            highlighterListWidget->insertItem( index + 1, item );

            setCurrentRow( index + 1 );
        } );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::setCurrentRow( int row )
{
    // ugly hack for mac
    dispatchToMainThread( [ this, row ]() { highlighterListWidget->setCurrentRow( row ); } );
}

void HighlighterSetEdit::updatePropertyFields()
{
    if ( highlighterListWidget->selectedItems().count() >= 1 )
        selectedRow_ = highlighterListWidget->row( highlighterListWidget->selectedItems().at( 0 ) );
    else
        selectedRow_ = -1;

    LOG_DEBUG << "updatePropertyFields(), row = " << selectedRow_;

    if ( selectedRow_ >= 0 ) {
        const Highlighter& currentHighlighter = highlighterSet_.highlighterList_.at( selectedRow_ );
        highlighterEdit_->setHighlighter( currentHighlighter );

        // Enable the buttons if needed
        removeHighlighterButton->setEnabled( true );
        upHighlighterButton->setEnabled( selectedRow_ > 0 );
        downHighlighterButton->setEnabled( selectedRow_ < ( highlighterListWidget->count() - 1 ) );
    }
    else {
        highlighterEdit_->reset();
        
        removeHighlighterButton->setEnabled( false );
        upHighlighterButton->setEnabled( false );
        downHighlighterButton->setEnabled( false );
    }
}

void HighlighterSetEdit::updateHighlighterProperties()
{
    LOG_DEBUG << "updateHighlighterProperties()";

    // If a row is selected
    if ( selectedRow_ >= 0 ) {
        Highlighter& currentHighlighter = highlighterSet_.highlighterList_[ selectedRow_ ];

        currentHighlighter = highlighterEdit_->highlighter();

        // Update the entry in the highlighterList widget
        updateItem( highlighterListWidget->currentItem(), currentHighlighter );

        Q_EMIT changed();
    }
}

void HighlighterSetEdit::populateHighlighterList()
{
    highlighterListWidget->clear();
    for ( const Highlighter& highlighter : klogg::as_const( highlighterSet_.highlighterList_ ) ) {
        auto* new_item = new QListWidgetItem();
        // new_item->setFlags( Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsEnabled );
        updateItem( new_item, highlighter );
        highlighterListWidget->addItem( new_item );
    }
}
