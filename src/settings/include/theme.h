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

#ifndef KLOGG_THEME_H
#define KLOGG_THEME_H

#include <QColor>
#include <QPalette>
#include <QString>

// Colors shared by the custom painted parts of the interface.
struct ThemeColors {
    QColor window;
    QColor base;
    QColor sidebar;
    QColor line;
    QColor text;
    QColor mutedText;
    QColor accent;
    QColor accentText;
    QColor accentSoft;
    QColor control;
    QColor highlight;
    QColor match;
    QColor tooltip;

    static const ThemeColors& light();
    static const ThemeColors& dark();

    // Light or dark colors, whichever suits the palette of the application. Lets
    // custom painted widgets look right with every style, not only the modern one.
    static const ThemeColors& current();

    static QColor blend( const QColor& back, const QColor& front, qreal ratio );

    QPalette palette() const;
    QString styleSheet() const;
};

#endif
