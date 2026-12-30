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

#include "assistanthistory.h"

#include <algorithm>
#include <vector>

#include <QDateTime>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QToolButton>
#include <QVBoxLayout>

#include "assistantoptions.h"

namespace {

constexpr size_t MaxSessions = 100;

QString age( const QDateTime& time )
{
    if ( !time.isValid() ) {
        return {};
    }
    const auto minutes = std::max( qint64{ 0 }, time.secsTo( QDateTime::currentDateTime() ) / 60 );
    if ( minutes < 1 ) {
        return AssistantHistory::tr( "now" );
    }
    if ( minutes < 60 ) {
        return AssistantHistory::tr( "%1 min ago" ).arg( minutes );
    }
    if ( minutes < 24 * 60 ) {
        return AssistantHistory::tr( "%1 h ago" ).arg( minutes / 60 );
    }
    return AssistantHistory::tr( "%n day(s) ago", nullptr,
                                 static_cast<int>( minutes / ( 24 * 60 ) ) );
}

// Shows the end of a long text as dots
class ElidedLabel : public QLabel {
  public:
    explicit ElidedLabel( const QString& text )
        : text_( text )
    {
        setTextFormat( Qt::PlainText );
        setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Fixed );
        setAttribute( Qt::WA_TransparentForMouseEvents );
        setText( text );
    }

  protected:
    void resizeEvent( QResizeEvent* event ) override
    {
        QLabel::resizeEvent( event );
        setText( fontMetrics().elidedText( text_, Qt::ElideRight, width() ) );
    }

  private:
    QString text_;
};

} // namespace

AssistantHistory::AssistantHistory( QWidget* parent )
    : QScrollArea( parent )
{
    auto* content = new QWidget;
    content->setObjectName( "assistantChat" );
    layout_ = new QVBoxLayout( content );
    layout_->setContentsMargins( 6, 6, 6, 6 );
    layout_->setSpacing( 2 );
    layout_->setAlignment( Qt::AlignTop );
    setFrameShape( QFrame::NoFrame );
    setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    setWidgetResizable( true );
    setWidget( content );
}

int AssistantHistory::count() const
{
    return count_;
}

void AssistantHistory::setSessions( const QJsonArray& sessions )
{
    while ( auto* item = layout_->takeAt( 0 ) ) {
        if ( item->widget() ) {
            item->widget()->hide();
            item->widget()->deleteLater();
        }
        delete item;
    }

    std::vector<std::pair<QDateTime, QJsonObject>> sorted;
    for ( const auto& value : sessions ) {
        const auto session = value.toObject();
        // Chats without a question have no title
        if ( !session.value( "title" ).toString().trimmed().isEmpty() ) {
            sorted.emplace_back(
                QDateTime::fromString( session.value( "updatedAt" ).toString(), Qt::ISODateWithMs )
                    .toLocalTime(),
                session );
        }
    }
    std::stable_sort( sorted.begin(), sorted.end(),
                      []( const auto& a, const auto& b ) { return a.first > b.first; } );
    sorted.resize( std::min( sorted.size(), MaxSessions ) );
    count_ = static_cast<int>( sorted.size() );

    auto* title = new QLabel( count_ > 0 ? tr( "Chats" ) : tr( "No earlier chats" ) );
    title->setObjectName( "sectionTitle" );
    title->setContentsMargins( 8, 4, 8, 4 );
    layout_->addWidget( title );

    for ( const auto& [ time, session ] : sorted ) {
        const auto id = session.value( "sessionId" ).toString();
        const auto text = session.value( "title" ).toString().simplified();

        auto* row = new ChoiceButton;
        row->setAccessibleName( text );
        row->setToolTip( text );
        auto* labels = new QVBoxLayout;
        labels->setSpacing( 1 );
        labels->addWidget( new ElidedLabel( text ) );
        auto* ageLabel = new ElidedLabel(
            QStringList{ age( time ), session.value( "agent" ).toString() }.join( " \u00b7 " ) );
        ageLabel->setObjectName( "assistantHint" );
        labels->addWidget( ageLabel );
        auto* rowLayout = new QHBoxLayout( row );
        rowLayout->setContentsMargins( 8, 5, 4, 5 );
        rowLayout->addLayout( labels, 1 );
        auto* deleteButton = new QToolButton;
        deleteButton->setText( QStringLiteral( "\u2715" ) );
        deleteButton->setToolTip( tr( "Delete this chat" ) );
        rowLayout->addWidget( deleteButton );
        connect( deleteButton, &QToolButton::clicked, this,
                 [ this, id ] { Q_EMIT deletionRequested( id ); } );
        row->setContentSize( { 0, 2 * fontMetrics().lineSpacing() + 16 } );
        layout_->addWidget( row );
        connect( row, &QPushButton::clicked, this, [ this, id ] { Q_EMIT picked( id ); } );
    }
}
