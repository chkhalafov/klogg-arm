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

#ifndef KLOGG_FILELIST_H
#define KLOGG_FILELIST_H

#include <vector>

#include <QListWidget>
#include <QString>

#include "loadingstatus.h"

struct FileListEntry {
    QString name;
    QString detail;
    QString path;
    DataStatus status = DataStatus::OLD_DATA;
};

// Flat list of files, as tall as its content.
class FileList : public QListWidget {
    Q_OBJECT

  public:
    enum class Mode {
        // Entries can be clicked
        Links,
        // Entries can also be closed and reordered, one of them is current
        OpenFiles,
    };

    FileList( const QString& iconName, Mode mode, QWidget* parent = nullptr );

    void setEntries( const std::vector<FileListEntry>& entries, int currentRow = -1 );

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

  Q_SIGNALS:
    void entryActivated( int row, const QString& path );
    void closeRequested( int row );
    void moveRequested( int from, int to );
    void entryMenuRequested( int row, const QPoint& globalPos );

  protected:
    void changeEvent( QEvent* event ) override;
    void contextMenuEvent( QContextMenuEvent* event ) override;
    void dragEnterEvent( QDragEnterEvent* event ) override;
    void dropEvent( QDropEvent* event ) override;
    void keyPressEvent( QKeyEvent* event ) override;
    void mousePressEvent( QMouseEvent* event ) override;
    void mouseReleaseEvent( QMouseEvent* event ) override;
    void startDrag( Qt::DropActions supportedActions ) override;

  private:
    void loadIcon();
    void activate( const QModelIndex& index );

    QString iconName_;
    Mode mode_;
    int openRow_ = -1;
    bool isClosePressed_ = false;
};

#endif
