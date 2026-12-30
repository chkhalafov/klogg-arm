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

#ifndef KLOGG_STARTPAGE_H
#define KLOGG_STARTPAGE_H

#include <vector>

#include <QWidget>

#include "filelist.h"

class QAction;
class QLabel;
class QToolButton;

// Shown in the main window as long as no file is open.
class StartPage : public QWidget {
    Q_OBJECT

  public:
    StartPage( QAction* openAction, QAction* openUrlAction, QAction* openClipboardAction,
               QWidget* parent = nullptr );

    void setRecentFiles( const std::vector<FileListEntry>& entries );

    void reTranslateUI();

  Q_SIGNALS:
    void recentFileActivated( const QString& path );

  protected:
    void changeEvent( QEvent* event ) override;

  private:
    void loadIcons();

    QLabel* title_;
    QLabel* subtitle_;
    QToolButton* openButton_;
    QToolButton* openUrlButton_;
    QToolButton* openClipboardButton_;
    QLabel* recentFilesTitle_;
    FileList* recentFiles_;
};

#endif
