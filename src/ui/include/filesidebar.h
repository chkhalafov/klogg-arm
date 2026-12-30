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

#ifndef KLOGG_FILESIDEBAR_H
#define KLOGG_FILESIDEBAR_H

#include <vector>

#include <QFrame>

#include "filelist.h"

class QAction;
class QLabel;
class QMenu;
class QToolButton;

// Panel at the left of the main window: open, favorite and recent files
// and the active highlighters.
class FileSidebar : public QFrame {
    Q_OBJECT

  public:
    FileSidebar( QAction* toggleAction, QAction* openAction, QMenu* highlightersMenu,
                 QWidget* parent = nullptr );

    void setOpenFiles( const std::vector<FileListEntry>& entries, int currentRow );
    void setFavorites( const std::vector<FileListEntry>& entries );
    void setRecentFiles( const std::vector<FileListEntry>& entries );
    void setActiveHighlighters( const QStringList& names );

    void reTranslateUI();

    FileList* openFiles() const
    {
        return openFiles_;
    }

  Q_SIGNALS:
    void favoriteActivated( const QString& path );
    void recentFileActivated( const QString& path );

  protected:
    void changeEvent( QEvent* event ) override;

  private:
    void loadIcons();

    QLabel* openFilesTitle_;
    QLabel* noOpenFiles_;
    QLabel* favoritesTitle_;
    QLabel* recentFilesTitle_;

    FileList* openFiles_;
    FileList* favorites_;
    FileList* recentFiles_;

    QToolButton* highlightersButton_;
    QStringList activeHighlighters_;
};

#endif
