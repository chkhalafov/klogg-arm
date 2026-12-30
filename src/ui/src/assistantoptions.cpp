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

#include "assistantoptions.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>

#include "segmentedcontrol.h"

namespace {

constexpr int PopupWidth = 270;
constexpr int MaxSegments = 6;

QString category( const QJsonObject& option )
{
    return option.value( "category" ).toString();
}

bool isModel( const QJsonObject& option )
{
    return category( option ) == QLatin1String( "model" )
           || option.value( "id" ).toString() == QLatin1String( "model" );
}

bool isEffort( const QJsonObject& option )
{
    return category( option ) == QLatin1String( "thought_level" );
}

QJsonObject currentChoice( const QJsonObject& option )
{
    for ( const auto& choice : AssistantOptions::choices( option ) ) {
        if ( choice.toObject().value( "value" ) == option.value( "currentValue" ) ) {
            return choice.toObject();
        }
    }
    return {};
}

QString choiceName( const QJsonObject& choice )
{
    auto name = choice.value( "name" ).toString();
    if ( name.compare( QLatin1String( "xhigh" ), Qt::CaseInsensitive ) == 0 ) {
        return AssistantOptions::tr( "Extra high" );
    }
    if ( !name.isEmpty() ) {
        name[ 0 ] = name[ 0 ].toUpper();
    }
    return name;
}

// Lets the agent act without asking
bool isUnattended( const QJsonObject& option )
{
    const auto value = option.value( "currentValue" ).toString();
    return ( AssistantOptions::isPermission( option ) && value == QLatin1String( "on" ) )
           || ( AssistantOptions::isMode( option )
                && ( value.endsWith( QLatin1String( "autopilot" ) )
                     || value == QLatin1String( "bypassPermissions" ) ) );
}

QLabel* makeLabel( const QString& text, const char* objectName )
{
    auto* label = new QLabel( text );
    label->setObjectName( objectName );
    label->setTextFormat( Qt::PlainText );
    label->setWordWrap( true );
    return label;
}

QPushButton* makeChoiceButton( const QJsonObject& choice, bool isCurrent )
{
    auto* button = new ChoiceButton;
    button->setCheckable( true );
    button->setChecked( isCurrent );
    button->setAccessibleName( choiceName( choice ) );

    auto* layout = new QVBoxLayout( button );
    layout->setContentsMargins( 10, 6, 10, 6 );
    layout->setSpacing( 1 );
    layout->addWidget( makeLabel( choiceName( choice ), "assistantChoiceName" ) );
    const auto description = choice.value( "description" ).toString();
    if ( !description.isEmpty() ) {
        layout->addWidget( makeLabel( description, "assistantHint" ) );
    }
    for ( auto* label : button->findChildren<QLabel*>() ) {
        label->setAttribute( Qt::WA_TransparentForMouseEvents );
    }
    button->setContentSize( { PopupWidth, layout->heightForWidth( PopupWidth ) } );
    return button;
}

} // namespace

ChoiceButton::ChoiceButton()
{
    setObjectName( "assistantChoice" );
    setSizePolicy( QSizePolicy::Preferred, QSizePolicy::Fixed );
}

void ChoiceButton::setContentSize( const QSize& size )
{
    contentSize_ = size;
    updateGeometry();
}

QSize ChoiceButton::sizeHint() const
{
    return contentSize_;
}

QSize ChoiceButton::minimumSizeHint() const
{
    return { 0, contentSize_.height() };
}

AssistantOptions::AssistantOptions( QWidget* parent )
    : QWidget( parent )
    , permissionButton_( new QToolButton )
    , models_( new QComboBox )
    , effortButton_( new QToolButton )
{
    models_->setSizeAdjustPolicy( QComboBox::AdjustToMinimumContentsLengthWithIcon );
    models_->setMinimumContentsLength( 6 );
    for ( auto* button : { permissionButton_, effortButton_ } ) {
        button->setObjectName( "assistantOption" );
        button->setFocusPolicy( Qt::TabFocus );
    }

    auto* layout = new QHBoxLayout( this );
    layout->setContentsMargins( 0, 0, 0, 0 );
    layout->setSpacing( 2 );
    layout->addWidget( permissionButton_ );
    layout->addWidget( models_, 1 );
    layout->addWidget( effortButton_ );

    connect( permissionButton_, &QToolButton::clicked, this, &AssistantOptions::showPermissions );
    connect( effortButton_, &QToolButton::clicked, this, &AssistantOptions::showEffort );
    connect( models_, QOverload<int>::of( &QComboBox::activated ), this, [ this ] {
        for ( const auto& option : options_ ) {
            if ( isModel( option.toObject() ) ) {
                Q_EMIT picked( option.toObject(), models_->currentData().toString() );
                return;
            }
        }
    } );

    reTranslateUI();
    setOptions( {} );
}

void AssistantOptions::reTranslateUI()
{
    permissionButton_->setToolTip( tr( "What the assistant may do without asking" ) );
    effortButton_->setToolTip( tr( "Options of the model" ) );
}

bool AssistantOptions::isPermission( const QJsonObject& option )
{
    return category( option ) == QLatin1String( "permissions" );
}

bool AssistantOptions::isMode( const QJsonObject& option )
{
    return category( option ) == QLatin1String( "mode" );
}

QJsonArray AssistantOptions::choices( const QJsonObject& option )
{
    QJsonArray result;
    for ( const auto& choice : option.value( "options" ).toArray() ) {
        const auto group = choice.toObject().value( "options" );
        if ( group.isArray() ) {
            for ( const auto& member : group.toArray() ) {
                result.append( member );
            }
        }
        else {
            result.append( choice );
        }
    }
    return result;
}

void AssistantOptions::setOptions( const QJsonArray& options )
{
    options_ = QJsonArray{};
    for ( const auto& option : options ) {
        // Other types may come with later versions of the protocol
        if ( option.toObject().value( "type" ).toString( "select" ) == QLatin1String( "select" ) ) {
            options_.append( option );
        }
    }

    models_->clear();
    QString permission;
    QString mode;
    auto isUsualMode = true;
    QString effort;
    auto hasModelOptions = false;
    auto isWarning = false;
    for ( const auto& value : options_ ) {
        const auto option = value.toObject();
        const auto current = option.value( "currentValue" ).toString();
        if ( isModel( option ) ) {
            for ( const auto& choice : choices( option ) ) {
                const auto model = choice.toObject();
                models_->addItem( model.value( "name" ).toString(),
                                  model.value( "value" ).toString() );
                models_->setItemData( models_->count() - 1,
                                      model.value( "description" ).toString(), Qt::ToolTipRole );
            }
            if ( models_->findData( current ) < 0 ) {
                models_->addItem( current, current );
            }
            models_->setCurrentIndex( models_->findData( current ) );
            models_->setToolTip( models_->currentText() );
        }
        else if ( isPermission( option ) || isMode( option ) ) {
            isWarning = isWarning || isUnattended( option );
            const auto name = choiceName( currentChoice( option ) );
            if ( isPermission( option ) ) {
                permission = name;
            }
            else {
                mode = name;
                isUsualMode = choices( option ).first().toObject().value( "value" )
                              == option.value( "currentValue" );
            }
        }
        else {
            hasModelOptions = true;
            if ( isEffort( option ) ) {
                effort = choiceName( currentChoice( option ) );
            }
        }
    }

    // An unusual mode says more than the permissions
    permissionButton_->setText( permission.isEmpty() || !isUsualMode ? mode : permission );
    permissionButton_->setVisible( !permissionButton_->text().isEmpty() );
    permissionButton_->setProperty( "warning", isWarning );
    permissionButton_->style()->unpolish( permissionButton_ );
    permissionButton_->style()->polish( permissionButton_ );
    models_->setVisible( models_->count() > 0 );
    effortButton_->setText( effort.isEmpty() ? tr( "Options" ) : effort );
    effortButton_->setVisible( hasModelOptions );
}

void AssistantOptions::popUp( QWidget* content, QToolButton* button )
{
    auto* menu = new QMenu( this );
    menu->setAttribute( Qt::WA_DeleteOnClose );
    auto* action = new QWidgetAction( menu );
    action->setDefaultWidget( content );
    menu->addAction( action );
    menu->popup( button->mapToGlobal( QPoint( 0, -menu->sizeHint().height() ) ) );
}

void AssistantOptions::showPermissions()
{
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout( content );
    layout->setContentsMargins( 4, 4, 4, 4 );
    layout->setSpacing( 2 );
    for ( const auto& value : options_ ) {
        const auto option = value.toObject();
        if ( !isPermission( option ) && !isMode( option ) ) {
            continue;
        }
        layout->addWidget( makeLabel( option.value( "name" ).toString(), "sectionTitle" ) );
        for ( const auto& choiceValue : choices( option ) ) {
            const auto choice = choiceValue.toObject();
            const auto id = choice.value( "value" ).toString();
            auto* button = makeChoiceButton( choice, choice.value( "value" )
                                                         == option.value( "currentValue" ) );
            layout->addWidget( button );
            connect( button, &QPushButton::clicked, this, [ this, content, option, id ] {
                content->window()->close();
                Q_EMIT picked( option, id );
            } );
        }
    }
    popUp( content, permissionButton_ );
}

void AssistantOptions::showEffort()
{
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout( content );
    layout->setContentsMargins( 10, 8, 10, 10 );
    layout->setSpacing( 6 );

    for ( const auto& value : options_ ) {
        const auto option = value.toObject();
        if ( isModel( option ) ) {
            const auto model = currentChoice( option );
            auto* name = makeLabel( models_->currentText(), "assistantChoiceName" );
            layout->insertWidget( 0, name );
            auto details = model.value( "description" ).toString();
            const auto usage
                = model.value( "_meta" ).toObject().value( "copilotUsage" ).toString();
            if ( !usage.isEmpty() ) {
                details.append( details.isEmpty() ? "" : "\n" )
                    .append( tr( "Usage: %1" ).arg( usage ) );
            }
            if ( !details.isEmpty() ) {
                layout->insertWidget( 1, makeLabel( details, "assistantHint" ) );
            }
            continue;
        }
        if ( isPermission( option ) || isMode( option ) ) {
            continue;
        }

        layout->addWidget( makeLabel( option.value( "name" ).toString(), "sectionTitle" ) );
        const auto all = choices( option );
        QStringList names;
        auto current = 0;
        for ( const auto& choice : all ) {
            if ( choice.toObject().value( "value" ) == option.value( "currentValue" ) ) {
                current = static_cast<int>( names.size() );
            }
            names << choiceName( choice.toObject() );
        }
        auto* hint = makeLabel( {}, "assistantHint" );
        const auto showHint = [ hint, all ]( int index ) {
            hint->setText( all.at( index ).toObject().value( "description" ).toString() );
        };
        const auto pick = [ this, option, all, showHint ]( int index ) {
            showHint( index );
            Q_EMIT picked( option, all.at( index ).toObject().value( "value" ).toString() );
        };
        if ( names.size() <= MaxSegments ) {
            auto* control = new SegmentedControl( names );
            control->setCurrentIndex( current );
            connect( control, &SegmentedControl::currentIndexChanged, this, pick );
            layout->addWidget( control );
        }
        else {
            auto* box = new QComboBox;
            box->addItems( names );
            box->setCurrentIndex( current );
            connect( box, QOverload<int>::of( &QComboBox::activated ), this, pick );
            layout->addWidget( box );
        }
        showHint( current );
        layout->addWidget( hint );
    }
    popUp( content, effortButton_ );
}
