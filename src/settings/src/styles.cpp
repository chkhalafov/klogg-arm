/*
 * Copyright (C) 2021 Anton Filimonov and other contributors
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

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>
#include <qcolor.h>

#include "configuration.h"
#include "log.h"
#include "styles.h"
#include "theme.h"

namespace {

bool isSystemDark()
{
#if QT_VERSION >= QT_VERSION_CHECK( 6, 5, 0 )
    const auto scheme = QGuiApplication::styleHints()->colorScheme();
    if ( scheme != Qt::ColorScheme::Unknown ) {
        return scheme == Qt::ColorScheme::Dark;
    }
#endif
    // Not the application palette: it may already be ours
    static const auto isDark = QPalette().color( QPalette::Window ).lightness() < 128;
    return isDark;
}

void applyModernStyle( bool isDark )
{
    const auto& colors = isDark ? ThemeColors::dark() : ThemeColors::light();
    qApp->setStyle( QStyleFactory::create( StyleManager::FusionKey ) );
    qApp->setPalette( colors.palette() );
    qApp->setStyleSheet( colors.styleSheet() );
}

} // namespace

QStringList StyleManager::availableStyles()
{
    QStringList styles;
#ifdef Q_OS_WIN
    styles << VistaKey;
    styles << WindowsKey;
    styles << FusionKey;
#else
    styles << QStyleFactory::keys();
#endif

    auto removedStyles = std::remove_if( styles.begin(), styles.end(), []( const QString& style ) {
        return style.startsWith( Gtk2Key, Qt::CaseInsensitive )
               || style.startsWith( Bb10Key, Qt::CaseInsensitive );
    } );

    styles.erase( removedStyles, styles.end() );

    styles << ModernKey << ModernLightKey << ModernDarkKey;
    styles << DarkStyleKey;

#ifndef Q_OS_MACOS
    styles << DarkWindowsStyleKey;
#endif

    std::sort( styles.begin(), styles.end(), []( const auto& lhs, const auto& rhs ) {
        return lhs.compare( rhs, Qt::CaseInsensitive ) < 0;
    } );

    return styles;
}

QString StyleManager::defaultPlatformStyle()
{
    return ModernKey;
}

bool StyleManager::isModernStyle( const QString& style )
{
    return style == ModernKey || style == ModernLightKey || style == ModernDarkKey;
}

QString StyleManager::migrateStyle( const QString& style )
{
    if ( style == DarkStyleKey ) {
        return ModernDarkKey;
    }

#if defined( Q_OS_WIN )
    const auto wasDefault = style == VistaKey;
#elif defined( Q_OS_MACOS )
    // Qt 5 calls the native style "macintosh", Qt 6 calls it "macOS"
    const auto wasDefault
        = style == MacintoshKey || style.compare( QLatin1String( "macos" ), Qt::CaseInsensitive ) == 0;
#else
    const auto wasDefault = style == FusionKey;
#endif
    return wasDefault ? QString{ ModernKey } : style;
}

void StyleManager::applyStyle( const QString& style )
{
    LOG_INFO << "Setting style to " << style;

    if ( isModernStyle( style ) ) {
#if QT_VERSION >= QT_VERSION_CHECK( 6, 8, 0 )
        // Keeps the title bar and native dialogs in line with the window
        auto* hints = QGuiApplication::styleHints();
        if ( style == ModernKey ) {
            hints->unsetColorScheme();
        }
        else {
            hints->setColorScheme( style == ModernDarkKey ? Qt::ColorScheme::Dark
                                                          : Qt::ColorScheme::Light );
        }
#endif
        applyModernStyle( style == ModernDarkKey || ( style == ModernKey && isSystemDark() ) );

#if QT_VERSION >= QT_VERSION_CHECK( 6, 5, 0 )
        if ( style == ModernKey ) {
            QObject::connect( QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, qApp,
                              []( Qt::ColorScheme ) { applyModernStyle( isSystemDark() ); } );
        }
#endif
    }
    else if ( style == DarkStyleKey || style == DarkWindowsStyleKey ) {
        const auto palette = Configuration::get().darkPalette();

        QPalette darkPalette;
        darkPalette.setColor( QPalette::Window, QColor( palette.at( "Window" ) ) );
        darkPalette.setColor( QPalette::WindowText, QColor( palette.at( "WindowText" ) ) );
        darkPalette.setColor( QPalette::Base, QColor( palette.at( "Base" ) ) );
        darkPalette.setColor( QPalette::AlternateBase, QColor( palette.at( "AlternateBase" ) ) );
        darkPalette.setColor( QPalette::ToolTipBase, QColor( palette.at( "ToolTipBase" ) ) );
        darkPalette.setColor( QPalette::ToolTipText, QColor( palette.at( "ToolTipText" ) ) );
        darkPalette.setColor( QPalette::Text, QColor( palette.at( "Text" ) ) );
        darkPalette.setColor( QPalette::Button, QColor( palette.at( "Button" ) ) );
        darkPalette.setColor( QPalette::ButtonText, QColor( palette.at( "ButtonText" ) ) );
        darkPalette.setColor( QPalette::Link, QColor( palette.at( "Link" ) ) );
        darkPalette.setColor( QPalette::Highlight, QColor( palette.at( "Highlight" ) ) );
        darkPalette.setColor( QPalette::HighlightedText,
                              QColor( palette.at( "HighlightedText" ) ) );

        darkPalette.setColor( QPalette::Active, QPalette::Button,
                              QColor( palette.at( "ActiveButton" ) ) );
        darkPalette.setColor( QPalette::Disabled, QPalette::ButtonText,
                              QColor( palette.at( "DisabledButtonText" ) ) );
        darkPalette.setColor( QPalette::Disabled, QPalette::WindowText,
                              QColor( palette.at( "DisabledWindowText" ) ) );
        darkPalette.setColor( QPalette::Disabled, QPalette::Text,
                              QColor( palette.at( "DisabledText" ) ) );
        darkPalette.setColor( QPalette::Disabled, QPalette::Light,
                              QColor( palette.at( "DisabledLight" ) ) );

        if ( style == DarkWindowsStyleKey ) {
            qApp->setStyle( QStyleFactory::create( WindowsKey ) );
        }
        else {
            qApp->setStyle( QStyleFactory::create( FusionKey ) );
        }

        qApp->setPalette( darkPalette );
    }
    else {
        qApp->setStyle( style );
        qApp->setStyleSheet( "" );
    }
}