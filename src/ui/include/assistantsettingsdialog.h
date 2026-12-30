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

#ifndef KLOGG_ASSISTANTSETTINGSDIALOG_H
#define KLOGG_ASSISTANTSETTINGSDIALOG_H

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

// Choice of the AI agent and the MCP servers it can use
class AssistantSettingsDialog : public QDialog {
    Q_OBJECT

  public:
    explicit AssistantSettingsDialog( QWidget* parent = nullptr );

    void accept() override;

  private:
    void showPreset();
    void openFile();

    QComboBox* agent_;
    QLineEdit* command_;
    QPlainTextEdit* mcpServers_;
    QLabel* error_;
};

#endif
