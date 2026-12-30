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

#ifndef KLOGG_ASSISTANTPANEL_H
#define KLOGG_ASSISTANTPANEL_H

#include <map>
#include <vector>

#include <QFrame>
#include <QPointer>
#include <QTextBrowser>

#include "acpclient.h"
#include "chatstore.h"

class LogToolsContext;
class LogToolsServer;
class QAction;
class AssistantHistory;
class AssistantOptions;
class QLabel;
class QPlainTextEdit;
class QScrollArea;
class QTimer;
class QProcess;
class QPushButton;
class QToolButton;
class QVBoxLayout;

// Answer of the assistant. As tall as its text, never loads anything.
class AssistantMessage : public QTextBrowser {
    Q_OBJECT

  public:
    explicit AssistantMessage( QWidget* parent = nullptr );

    void append( const QString& markdown );
    QString markdown() const;

    QVariant loadResource( int type, const QUrl& name ) override;

  protected:
    void resizeEvent( QResizeEvent* event ) override;
    void wheelEvent( QWheelEvent* event ) override;

  private:
    void render();
    void fitHeight();

    QString markdown_;
    QTimer* renderTimer_;
};

// Chat with an AI agent about the open logs
class AssistantPanel : public QFrame {
    Q_OBJECT

  public:
    AssistantPanel( LogToolsContext& context, QAction* toggleAction, QWidget* parent = nullptr );
    ~AssistantPanel() override;

    void loadIcons();
    void reTranslateUI();

    void send( const QString& text );

  public Q_SLOTS:
    void newChat();
    void signIn();
    void signOut();
    void editSettings();

    // The shortcuts of the window take these keys from the texts in the panel.
    // False if none of the texts has the focus.
    bool copy();
    bool selectAll();

  protected:
    bool eventFilter( QObject* object, QEvent* event ) override;
    void showEvent( QShowEvent* event ) override;

  private:
    struct Permission {
        QJsonValue requestId;
        QPointer<QWidget> buttons;
        QPointer<QLabel> decision;
    };

    // Readable text for calls of the log tools, empty for other tools
    static QString logToolTitle( const QString& title, const QJsonObject& input );

    bool isSignedIn() const;
    void setSignedIn( bool isSignedIn );
    void finishSignOut( const QString& error );
    void resetChat();
    // Runs the agent for the chat, or only for a login or a logout
    bool connectAgent( bool isLogin );
    void sendPending();
    void stopTurn();
    void updateState();
    void addToChat( QWidget* widget );
    QFrame* addCard( const QString& text );
    QLabel* addNote( const QString& text, const char* objectName );
    void addMessage( const QString& text );
    void showMessage( const QString& text );
    void showToolCall( const QJsonObject& toolCall );
    void showPermission( const QJsonValue& requestId, const QJsonObject& toolCall,
                         const QJsonArray& options );
    void showLogin( const QJsonArray& methods );
    void closeLoginCard();
    void stopLogin();
    void logIn( const QJsonObject& method );
    void runLogin( const QStringList& command );
    // Leaves the current chat and goes on with this one
    void openChat( Chat chat );
    void reopenChat();
    void pickChat( const QString& id );
    void deleteChat( const QString& id );
    void saveChat();
    // Shows what is saved of the chat
    void showChat();
    // Session of the current agent which knows the whole chat, if there is one
    QString knownSession() const;
    // The chat as text, for an agent which does not know it
    QString transcript() const;
    // Agents repeat an earlier chat. Only needed if klogg has not saved it.
    bool isRepeated() const;
    void clearChat();
    void refreshHistory();
    QJsonArray mcpServers();
    void showQuestion( const QString& text );
    void showOptions( const QJsonArray& options );
    void rememberOption( const QJsonObject& option, const QString& value );
    // Brings back what the user has chosen earlier. True if that needs an answer first.
    bool restoreOption( const QJsonArray& options );
    void showHistory( bool isShown );
    void openLink( const QUrl& url );
    void decide( size_t permission, const QString& optionId, const QString& decision );

    LogToolsContext& context_;
    LogToolsServer* server_;
    AcpClient* client_;
    QStringList agentCommand_;
    Chat chat_;
    bool isChatChanged_ = false;
    bool isImporting_ = false;
    // What the current agent remembers
    QJsonArray agentSessions_;
    bool canDeleteSessions_ = false;

    QLabel* title_;
    AssistantOptions* options_;
    QToolButton* signOutButton_;
    QToolButton* historyButton_;
    QToolButton* newChatButton_;
    QToolButton* settingsButton_;
    QScrollArea* scrollArea_;
    QVBoxLayout* chatLayout_;
    AssistantHistory* history_;
    QLabel* intro_;
    QPushButton* signInButton_;
    QLabel* status_;
    QPlainTextEdit* input_;
    QToolButton* sendButton_;

    QPointer<AssistantMessage> currentMessage_;
    std::map<QString, QPointer<QLabel>> toolCalls_;
    std::map<QString, QString> toolTitles_;
    // Tools which are saved in the chat already
    QStringList savedTools_;
    std::vector<Permission> permissions_;
    QPointer<QFrame> loginCard_;
    QPointer<QProcess> loginProcess_;
    QTimer* signOutTimer_;
    bool isSigningIn_ = false;
    bool isSigningOut_ = false;
    QString pendingText_;
    bool isFirstPrompt_ = true;
    bool isHistoryShown_ = false;
    // Options which were brought back in this chat already
    QStringList restoredOptions_;
    bool hasOptions_ = false;
    bool isAtEnd_ = true;
};

#endif
