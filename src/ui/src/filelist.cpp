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

#include "filelist.h"

#include <QContextMenuEvent>
#include <QDropEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>

#include "iconloader.h"
#include "theme.h"

namespace {

constexpr int DetailRole = Qt::UserRole;
constexpr int PathRole = Qt::UserRole + 1;
constexpr int StatusRole = Qt::UserRole + 2;

constexpr int IconSize = 16;
constexpr int Padding = 10;
constexpr int CloseAreaWidth = 28;

QFont detailFont( const QFont& font )
{
    auto smaller = font;
    if ( font.pointSizeF() > 0 ) {
        smaller.setPointSizeF( font.pointSizeF() * 0.86 );
    }
    return smaller;
}

QRect closeArea( const QRect& itemRect )
{
    return { itemRect.right() - CloseAreaWidth, itemRect.top(), CloseAreaWidth,
             itemRect.height() };
}

class FileListDelegate : public QStyledItemDelegate {
  public:
    FileListDelegate( bool isClosable, QObject* parent )
        : QStyledItemDelegate( parent )
        , isClosable_( isClosable )
    {
    }

    QSize sizeHint( const QStyleOptionViewItem& option, const QModelIndex& index ) const override
    {
        auto height = option.fontMetrics.height() + 14;
        if ( !index.data( DetailRole ).toString().isEmpty() ) {
            height += QFontMetrics( detailFont( option.font ) ).height() + 1;
        }
        return { 0, height };
    }

    void paint( QPainter* painter, const QStyleOptionViewItem& option,
                const QModelIndex& index ) const override
    {
        const auto& colors = ThemeColors::current();
        const auto isCurrent = option.state.testFlag( QStyle::State_Selected );
        const auto isHovered = option.state.testFlag( QStyle::State_MouseOver );
        const auto isFocused = option.state.testFlag( QStyle::State_HasFocus );

        painter->save();
        painter->setRenderHint( QPainter::Antialiasing );

        if ( isCurrent || isHovered || isFocused ) {
            painter->setPen( isFocused ? QPen( colors.accent ) : QPen( Qt::NoPen ) );
            painter->setBrush( isCurrent ? colors.accentSoft
                                         : ThemeColors::blend( colors.sidebar, colors.text, 0.07 ) );
            painter->drawRoundedRect( QRectF( option.rect ).adjusted( 0.5, 1, -0.5, -1 ), 7, 7 );
        }

        auto content = option.rect.adjusted( Padding, 0, -Padding, 0 );
        const auto icon = qvariant_cast<QIcon>( index.data( Qt::DecorationRole ) );
        icon.paint( painter,
                    QRect( content.left(), content.center().y() - IconSize / 2, IconSize, IconSize ),
                    Qt::AlignCenter, QIcon::Normal, isCurrent ? QIcon::On : QIcon::Off );
        content.setLeft( content.left() + IconSize + 9 );

        const auto close = closeArea( option.rect );
        const auto status = static_cast<DataStatus>( index.data( StatusRole ).toInt() );
        if ( isClosable_ && isHovered ) {
            painter->setPen( QPen( colors.mutedText, 1.4, Qt::SolidLine, Qt::RoundCap ) );
            const auto center = QRectF( close ).center();
            painter->drawLine( center + QPointF( -3.5, -3.5 ), center + QPointF( 3.5, 3.5 ) );
            painter->drawLine( center + QPointF( -3.5, 3.5 ), center + QPointF( 3.5, -3.5 ) );
            content.setRight( close.left() );
        }
        else if ( status != DataStatus::OLD_DATA ) {
            painter->setPen( Qt::NoPen );
            painter->setBrush( status == DataStatus::NEW_FILTERED_DATA ? colors.match
                                                                       : colors.accent );
            painter->drawEllipse( QRectF( close ).center(), 3.5, 3.5 );
            content.setRight( close.left() );
        }

        auto nameFont = option.font;
        nameFont.setBold( isCurrent );
        const auto detail = index.data( DetailRole ).toString();

        auto nameRect = content;
        if ( !detail.isEmpty() ) {
            const auto smallFont = detailFont( option.font );
            const auto detailHeight = QFontMetrics( smallFont ).height();
            const auto nameHeight = QFontMetrics( nameFont ).height();
            const auto top = content.top() + ( content.height() - nameHeight - detailHeight ) / 2;
            nameRect = QRect( content.left(), top, content.width(), nameHeight );

            painter->setFont( smallFont );
            painter->setPen( colors.mutedText );
            painter->drawText(
                QRect( content.left(), nameRect.bottom() + 1, content.width(), detailHeight ),
                Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                QFontMetrics( smallFont ).elidedText( detail, Qt::ElideMiddle, content.width() ) );
        }

        painter->setFont( nameFont );
        painter->setPen( colors.text );
        painter->drawText( nameRect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine,
                           QFontMetrics( nameFont ).elidedText( index.data().toString(),
                                                                Qt::ElideMiddle,
                                                                nameRect.width() ) );
        painter->restore();
    }

  private:
    bool isClosable_;
};

} // namespace

FileList::FileList( const QString& iconName, Mode mode, QWidget* parent )
    : QListWidget( parent )
    , iconName_( iconName )
    , mode_( mode )
{
    setItemDelegate( new FileListDelegate( mode == Mode::OpenFiles, this ) );
    setFrameShape( QFrame::NoFrame );
    setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    setVerticalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
    setMouseTracking( true );
    viewport()->setAutoFillBackground( false );
    // Clicking must not take the focus away from the log
    setFocusPolicy( Qt::TabFocus );
    setSelectionMode( mode == Mode::OpenFiles ? QAbstractItemView::SingleSelection
                                              : QAbstractItemView::NoSelection );
    if ( mode == Mode::OpenFiles ) {
        setDragDropMode( QAbstractItemView::InternalMove );
    }

    connect( this, &QListWidget::clicked, this, &FileList::activate );
}

void FileList::setEntries( const std::vector<FileListEntry>& entries, int currentRow )
{
    clear();
    for ( const auto& entry : entries ) {
        auto* item = new QListWidgetItem( entry.name, this );
        item->setToolTip( entry.path );
        item->setData( DetailRole, entry.detail );
        item->setData( PathRole, entry.path );
        item->setData( StatusRole, static_cast<int>( entry.status ) );
    }
    loadIcon();
    openRow_ = currentRow;
    setCurrentRow( currentRow );
    updateGeometry();
}

QSize FileList::sizeHint() const
{
    auto height = 0;
    for ( auto row = 0; row < count(); ++row ) {
        height += sizeHintForRow( row );
    }
    return { 160, height };
}

QSize FileList::minimumSizeHint() const
{
    return { 80, sizeHint().height() };
}

void FileList::loadIcon()
{
    const auto icon = IconLoader( this ).load( iconName_ );
    for ( auto row = 0; row < count(); ++row ) {
        item( row )->setIcon( icon );
    }
}

void FileList::activate( const QModelIndex& index )
{
    if ( index.isValid() ) {
        Q_EMIT entryActivated( index.row(), index.data( PathRole ).toString() );
    }
}

void FileList::changeEvent( QEvent* event )
{
    QListWidget::changeEvent( event );
    if ( event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange ) {
        loadIcon();
        updateGeometry();
    }
}

void FileList::contextMenuEvent( QContextMenuEvent* event )
{
    const auto index = indexAt( viewport()->mapFromGlobal( event->globalPos() ) );
    if ( index.isValid() ) {
        Q_EMIT entryMenuRequested( index.row(), event->globalPos() );
    }
}

void FileList::dragEnterEvent( QDragEnterEvent* event )
{
    // Files dropped from other applications are handled by the main window
    if ( event->source() == this ) {
        QListWidget::dragEnterEvent( event );
    }
    else {
        event->ignore();
    }
}

void FileList::dropEvent( QDropEvent* event )
{
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
    const auto target = indexAt( event->position().toPoint() );
#else
    const auto target = indexAt( event->pos() );
#endif
    const auto from = currentRow();
    auto to = target.isValid() ? target.row() : count();
    if ( target.isValid() && dropIndicatorPosition() == QAbstractItemView::BelowItem ) {
        ++to;
    }
    if ( to > from ) {
        --to;
    }

    // The owner moves the file and refreshes the list, so Qt must not remove the row
    event->setDropAction( Qt::CopyAction );
    event->accept();
    setState( QAbstractItemView::NoState );

    if ( from >= 0 && from != to ) {
        Q_EMIT moveRequested( from, to );
    }
}

void FileList::keyPressEvent( QKeyEvent* event )
{
    if ( event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter ) {
        activate( currentIndex() );
    }
    else {
        QListWidget::keyPressEvent( event );
    }
}

void FileList::mousePressEvent( QMouseEvent* event )
{
    isClosePressed_ = false;
    if ( mode_ == Mode::OpenFiles ) {
        const auto index = indexAt( event->pos() );
        isClosePressed_ = index.isValid()
                          && ( event->button() == Qt::MiddleButton
                               || ( event->button() == Qt::LeftButton
                                    && closeArea( visualRect( index ) ).contains( event->pos() ) ) );
    }

    // Other buttons would change the current row without opening the file
    if ( !isClosePressed_ && event->button() == Qt::LeftButton ) {
        QListWidget::mousePressEvent( event );
    }
}

void FileList::mouseReleaseEvent( QMouseEvent* event )
{
    if ( isClosePressed_ ) {
        isClosePressed_ = false;
        const auto index = indexAt( event->pos() );
        if ( index.isValid()
             && ( event->button() == Qt::MiddleButton
                  || closeArea( visualRect( index ) ).contains( event->pos() ) ) ) {
            Q_EMIT closeRequested( index.row() );
        }
        return;
    }
    QListWidget::mouseReleaseEvent( event );
    // Pressing the button already moved the selection. If that was a click, the
    // owner opens the file and refreshes the list, otherwise it has to go back.
    setCurrentRow( openRow_ );
}

void FileList::startDrag( Qt::DropActions supportedActions )
{
    QListWidget::startDrag( supportedActions );
    setCurrentRow( openRow_ );
}
