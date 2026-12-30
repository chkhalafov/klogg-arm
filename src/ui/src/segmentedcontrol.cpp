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

#include "segmentedcontrol.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPushButton>

#include "containers.h"

SegmentedControl::SegmentedControl( const QStringList& labels, QWidget* parent )
    : QFrame( parent )
    , group_( new QButtonGroup( this ) )
{
    setObjectName( "segmentedControl" );
    setSizePolicy( QSizePolicy::Maximum, QSizePolicy::Fixed );

    auto* layout = new QHBoxLayout( this );
    layout->setContentsMargins( 2, 2, 2, 2 );
    layout->setSpacing( 0 );

    for ( const auto& label : labels ) {
        auto* button = new QPushButton( label );
        button->setCheckable( true );
        button->setAutoDefault( false );
        // Clicking must not take the focus away from the log
        button->setFocusPolicy( Qt::TabFocus );
        group_->addButton( button, count() );
        layout->addWidget( button );
    }

    if ( count() > 0 ) {
        group_->button( 0 )->setChecked( true );
    }

    connect( group_, QOverload<QAbstractButton*, bool>::of( &QButtonGroup::buttonToggled ), this,
             [ this ]( QAbstractButton* button, bool isChecked ) {
                 if ( isChecked ) {
                     Q_EMIT currentIndexChanged( group_->id( button ) );
                 }
             } );
}

int SegmentedControl::count() const
{
    return static_cast<int>( klogg::isize( group_->buttons() ) );
}

int SegmentedControl::currentIndex() const
{
    return group_->checkedId();
}

void SegmentedControl::setCurrentIndex( int index )
{
    if ( auto* button = group_->button( index ) ) {
        button->setChecked( true );
    }
}
