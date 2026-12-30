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

#ifndef KLOGG_ASSISTANTOPTIONS_H
#define KLOGG_ASSISTANTOPTIONS_H

#include <QJsonArray>
#include <QJsonObject>
#include <QPushButton>
#include <QWidget>

class QComboBox;
class QToolButton;

// Button with other widgets inside. Buttons do not ask their layout for the size, and
// style sheets take the place of a fixed one.
class ChoiceButton : public QPushButton {
  public:
    ChoiceButton();
    void setContentSize( const QSize& size );

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

  private:
    QSize contentSize_;
};

// Permissions, model and effort of a chat. What there is to choose comes from the agent.
class AssistantOptions : public QWidget {
    Q_OBJECT

  public:
    explicit AssistantOptions( QWidget* parent = nullptr );

    void reTranslateUI();

    // Options in the format of the Agent Client Protocol
    void setOptions( const QJsonArray& options );

    // Permissions decide what the agent may do without asking
    static bool isPermission( const QJsonObject& option );
    // The mode belongs to a single chat. Other choices are kept for the next ones.
    static bool isMode( const QJsonObject& option );
    // Choices of an option, without their groups
    static QJsonArray choices( const QJsonObject& option );

  Q_SIGNALS:
    void picked( const QJsonObject& option, const QString& value );

  private:
    void showPermissions();
    void showEffort();
    void popUp( QWidget* content, QToolButton* button );

    QJsonArray options_;
    QToolButton* permissionButton_;
    QComboBox* models_;
    QToolButton* effortButton_;
};

#endif
