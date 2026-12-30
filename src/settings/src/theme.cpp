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

#include "theme.h"

#include <QGuiApplication>

const ThemeColors& ThemeColors::light()
{
    static const ThemeColors colors{
        QColor( "#F7F8F9" ), QColor( "#FFFFFF" ), QColor( "#EEF1F3" ), QColor( "#DCE1E5" ),
        QColor( "#182026" ), QColor( "#56626C" ), QColor( "#0A6472" ), QColor( "#FFFFFF" ),
        QColor( "#D9ECEF" ), QColor( "#FFFFFF" ), QColor( "#BFE0E6" ), QColor( "#D98E00" ),
        QColor( "#FFFFFF" ),
    };
    return colors;
}

const ThemeColors& ThemeColors::dark()
{
    static const ThemeColors colors{
        QColor( "#1A2025" ), QColor( "#151A1E" ), QColor( "#1D2328" ), QColor( "#2D353B" ),
        QColor( "#E6EBEE" ), QColor( "#A0ACB5" ), QColor( "#5CC3D1" ), QColor( "#0C1A1D" ),
        QColor( "#1F3F46" ), QColor( "#242C32" ), QColor( "#2A5661" ), QColor( "#F0B429" ),
        QColor( "#242C32" ),
    };
    return colors;
}

const ThemeColors& ThemeColors::current()
{
    return QGuiApplication::palette().color( QPalette::Window ).lightness() < 128 ? dark() : light();
}

QColor ThemeColors::blend( const QColor& back, const QColor& front, qreal ratio )
{
    const auto mix = [ ratio ]( int a, int b ) { return qRound( a + ( b - a ) * ratio ); };
    return QColor( mix( back.red(), front.red() ), mix( back.green(), front.green() ),
                   mix( back.blue(), front.blue() ) );
}

QPalette ThemeColors::palette() const
{
    const auto disabledText = blend( window, text, 0.45 );

    QPalette p( text, control, blend( control, Qt::white, 0.3 ), blend( window, Qt::black, 0.4 ),
                line, text, text, base, window );
    p.setColor( QPalette::AlternateBase, sidebar );
    p.setColor( QPalette::ToolTipBase, tooltip );
    p.setColor( QPalette::ToolTipText, text );
    p.setColor( QPalette::PlaceholderText, mutedText );
    p.setColor( QPalette::Link, accent );
    p.setColor( QPalette::LinkVisited, accent );
    p.setColor( QPalette::Highlight, highlight );
    p.setColor( QPalette::HighlightedText, text );
#if QT_VERSION >= QT_VERSION_CHECK( 6, 6, 0 )
    p.setColor( QPalette::Accent, accent );
#endif
    for ( const auto role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } ) {
        p.setColor( QPalette::Disabled, role, disabledText );
    }
    return p;
}

QString ThemeColors::styleSheet() const
{
    // Only shapes and spacing live here. Widgets which change their palette at
    // runtime (such as InfoLine) are left alone on purpose.
    auto sheet = QStringLiteral( R"(
QToolTip { background: @control; color: @text; border: 1px solid @line; padding: 4px 6px; }

QLineEdit, QComboBox, QKeySequenceEdit {
    background: @control; color: @text; border: 1px solid @line; border-radius: 7px;
    padding: 3px 8px; min-height: 20px; }
QLineEdit:focus, QComboBox:focus { border-color: @accent; }
QLineEdit:disabled, QComboBox:disabled { background: @window; color: @muted; }
QKeySequenceEdit { padding: 0; }
QKeySequenceEdit QLineEdit, QComboBox QLineEdit, QSpinBox QLineEdit, QDoubleSpinBox QLineEdit {
    border: 0; padding: 0; background: transparent; }
QComboBox::drop-down { border: 0; width: 22px; }
QComboBox::down-arrow { image: url(:/images/modern/chevron-@mode.png); width: 12px; height: 12px; }
QComboBox QAbstractItemView { background: @control; border: 1px solid @line; outline: 0; }
QComboBox QAbstractItemView::item { min-height: 26px; padding: 0 6px; }

QPushButton { background: @control; color: @text; border: 1px solid @line; border-radius: 7px;
    padding: 4px 14px; min-height: 20px; }
QPushButton:hover { background: @hover; }
QPushButton:pressed, QPushButton:checked { background: @soft; }
QPushButton:default { background: @accent; color: @accentText; border-color: @accent; }
QPushButton:disabled { background: @window; color: @muted; border-color: @line; }

QToolButton { background: transparent; color: @text; border: 0; border-radius: 7px; padding: 5px; }
QToolButton:hover { background: @hover; }
QToolButton:pressed, QToolButton:checked { background: @soft; color: @accent; }
QToolButton:disabled { color: @muted; }
QToolButton::menu-indicator { image: none; }

QDialogButtonBox { dialogbuttonbox-buttons-have-icons: 0; }
QCheckBox { spacing: 7px; }
QCheckBox::indicator, QAbstractItemView::indicator {
    width: 14px; height: 14px; border: 1px solid @muted; border-radius: 4px; background: @control; }
QCheckBox::indicator:checked, QAbstractItemView::indicator:checked {
    background: @accent; border-color: @accent; image: url(:/images/modern/check-@mode.png); }
QCheckBox::indicator:disabled { border-color: @line; }

QTabWidget::pane { border: 0; }
QTabBar { qproperty-drawBase: 0; }
QTabBar::tear { width: 0; image: none; }
QTabBar::tab { background: transparent; color: @muted; border: 0;
    border-bottom: 2px solid transparent; padding: 6px 12px; min-height: 18px; }
QTabBar::tab:hover { color: @text; }
QTabBar::tab:selected { color: @text; border-bottom-color: @accent; }
QTabBar::close-button { image: url(:/images/modern/close-@mode.png); width: 12px; height: 12px;
    subcontrol-position: right; border-radius: 3px; }
QTabBar::close-button:hover { background: @hover; }

QListView, QTreeView, QTableView { background: @base; border: 1px solid @line; border-radius: 7px;
    outline: 0; }
QHeaderView::section { background: @window; color: @muted; border: 0;
    border-bottom: 1px solid @line; padding: 5px 8px; }
QGroupBox { border: 1px solid @line; border-radius: 8px; margin-top: 20px; padding-top: 6px; }
QGroupBox::title { subcontrol-origin: margin; left: 4px; top: 2px; color: @muted; }

QScrollBar { background: transparent; border: 0; }
QScrollBar:vertical { width: 12px; }
QScrollBar:horizontal { height: 12px; }
QScrollBar::handle { background: @handle; border-radius: 4px; margin: 2px; }
QScrollBar::handle:vertical { min-height: 32px; }
QScrollBar::handle:horizontal { min-width: 32px; }
QScrollBar::handle:hover { background: @muted; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QSplitter::handle { background: @line; }

#fileSidebar { background: @sidebar; }
#fileSidebar #toggleButton:checked { background: transparent; }
#fileSidebar #toggleButton:hover { background: @hover; }
#fileSidebar QScrollArea, #fileSidebar #sidebarSections { background: transparent; border: 0; }
#fileSidebar QListWidget, #startPage QListWidget { background: transparent; border: 0; }
#sectionTitle, #emptyHint { color: @muted; }
#headerBar { background: @window; border: 0; border-bottom: 1px solid @line; padding: 0; spacing: 2px; }
#statusStrip { border-top: 1px solid @line; }
#statusStrip QLabel { color: @muted; }
#searchPanel { border-bottom: 1px solid @line; }
#searchField { background: @control; border: 1px solid @muted; border-radius: 9px; }
#searchField QComboBox { background: transparent; border: 0; padding: 3px 2px; }
#searchField QToolButton { color: @muted; padding: 4px 6px; }
#searchField QToolButton:checked { color: @accent; }
#searchPanel #searchButton, #startPage #openFileButton {
    background: @accent; color: @accentText; padding: 7px 18px; border-radius: 9px; }
#searchPanel #searchButton:hover, #startPage #openFileButton:hover { background: @accentHover; }
#searchPanel #stopButton { background: @soft; color: @accent; padding: 7px 18px; border-radius: 9px; }
#searchPanel #predefinedFilters { border-radius: 9px; padding: 5px 10px; }
#segmentedControl { background: @line; border-radius: 8px; }
#segmentedControl QPushButton { background: transparent; color: @muted; border: 0;
    border-radius: 6px; padding: 3px 11px; min-height: 18px; }
#segmentedControl QPushButton:checked { background: @control; color: @text; }
#assistantPanel, #assistantChat, #assistantPanel QScrollArea { background: @window; border: 0; }
#assistantHint { color: @muted; }
#assistantError { color: @error; }
#assistantQuestion { background: @soft; border-radius: 10px; padding: 8px 11px; }
#assistantMessage { background: transparent; border: 0; padding: 0; }
#assistantCard { background: @control; border: 1px solid @line; border-radius: 10px; }
#assistantInput { background: @control; border: 1px solid @muted; border-radius: 10px; }
#assistantInput QPlainTextEdit { background: transparent; border: 0; }
#assistantOption { color: @muted; padding: 4px 6px; }
#assistantOption[warning="true"] { color: @error; }
#assistantOption:disabled { color: @muted; }
#assistantChoice { background: transparent; border: 0; padding: 0; min-height: 0; text-align: left; }
#assistantChoice:hover { background: @hover; }
#assistantChoice:checked { background: @soft; }
#assistantChoiceName { font-weight: 600; }
#assistantInput QComboBox { background: transparent; border: 0; color: @muted; padding: 3px 2px; }
#assistantToggle:checked { background: transparent; }
#assistantToggle:hover { background: @hover; }
#assistantSend { background: @accent; color: @accentText; padding: 6px 15px; border-radius: 8px; }
#assistantCode { font-size: 20px; font-weight: 600; }
#assistantSend:hover { background: @accentHover; }
#assistantSend:disabled { background: @line; color: @muted; }
#startPage { background: @base; }
#startPage #subtitle { color: @muted; }
#startPage #dropZone { background: @window; border: 1px dashed @muted; border-radius: 14px; }
#startPage #dropZone QToolButton { padding: 7px 14px; border-radius: 9px; }
#startPage #secondaryButton { background: @control; border: 1px solid @line; }
#startPage #secondaryButton:hover { background: @hover; }
)" );

    const auto isDark = base.lightness() < 128;
    // Longer names first, so that @accent does not eat the start of @accentText
    const std::pair<const char*, QString> tokens[] = {
        { "@accentHover", blend( accent, text, 0.2 ).name() },
        { "@accentText", accentText.name() },
        { "@accent", accent.name() },
        { "@control", control.name() },
        { "@sidebar", sidebar.name() },
        { "@window", window.name() },
        { "@error", isDark ? QStringLiteral( "#ff9b8f" ) : QStringLiteral( "#b3261e" ) },
        { "@handle", blend( window, text, 0.25 ).name() },
        { "@hover", blend( window, text, 0.08 ).name() },
        { "@muted", mutedText.name() },
        { "@base", base.name() },
        { "@line", line.name() },
        { "@mode", isDark ? QStringLiteral( "dark" ) : QStringLiteral( "light" ) },
        { "@soft", accentSoft.name() },
        { "@text", text.name() },
    };
    for ( const auto& token : tokens ) {
        sheet.replace( QLatin1String( token.first ), token.second );
    }
    return sheet;
}
