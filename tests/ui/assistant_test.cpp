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

#include <algorithm>

#include <catch2/catch.hpp>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLabel>
#include <QLocalSocket>
#include <QProcess>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTest>
#include <QToolButton>

#include "test_utils.h"

#include "agentcommand.h"
#include "assistanthistory.h"
#include "assistantpanel.h"
#include "chatstore.h"
#include "configuration.h"
#include "logdata.h"
#include "logtoolsserver.h"
#include "mcpservers.h"

namespace {

class FakeContext : public LogToolsContext {
  public:
    std::vector<File> files() const override
    {
        return openFiles;
    }
    OptionalLineNumber currentLine() const override
    {
        return 1_lnum;
    }
    QString selectedText() const override
    {
        return "selected";
    }
    QString searchPattern() const override
    {
        return {};
    }
    void showLine( const QString&, LineNumber line ) override
    {
        shownLine = line;
    }
    void showSearch( const QString&, const QString& pattern, bool, bool ) override
    {
        shownSearch = pattern;
    }

    std::vector<File> openFiles;
    OptionalLineNumber shownLine;
    QString shownSearch;
};

QPushButton* findButton( const QWidget& parent, const QString& text )
{
    for ( auto* button : parent.findChildren<QPushButton*>() ) {
        if ( button->text() == text ) {
            return button;
        }
    }
    return nullptr;
}

} // namespace

SCENARIO( "MCP servers of the user", "[assistant]" )
{
    const auto environment = QProcessEnvironment::systemEnvironment();
    const auto program = QCoreApplication::applicationFilePath();

    REQUIRE( McpServers::parse( "", environment ).servers.isEmpty() );

    const auto parsed = McpServers::parse(
        QString( R"({ "mcpServers": {
            "local": { "command": "%1", "args": [ "-y" ], "env": { "A": "b" } },
            "remote": { "url": "https://example.com/mcp", "headers": { "X": "y" } } } })" )
            .arg( program ),
        environment );
    REQUIRE( parsed.error.isEmpty() );
    REQUIRE( parsed.servers.size() == 2 );
    const auto local = parsed.servers.at( 0 ).toObject();
    REQUIRE( local.value( "command" ).toString() == program );
    REQUIRE( local.value( "env" ).toArray().first().toObject().value( "name" ) == "A" );
    const auto remote = parsed.servers.at( 1 ).toObject();
    REQUIRE( remote.value( "type" ) == "http" );
    REQUIRE( remote.value( "headers" ).toArray().first().toObject().value( "value" ) == "y" );

    // As VS Code writes it
    qputenv( "KLOGG_TEST_TOKEN", "secret" );
    const auto vsCode = McpServers::parse(
        R"({ // comment
            "servers": { "remote": { "url": "https://example.com//mcp",
                                     "headers": { "X": "Bearer ${env:KLOGG_TEST_TOKEN}" }, },
                         "off": { "disabled": true }, /* the last */ } })",
        QProcessEnvironment::systemEnvironment() );
    qunsetenv( "KLOGG_TEST_TOKEN" );
    REQUIRE( vsCode.error.isEmpty() );
    REQUIRE( vsCode.servers.size() == 1 );
    const auto server = vsCode.servers.at( 0 ).toObject();
    REQUIRE( server.value( "url" ) == "https://example.com//mcp" );
    REQUIRE( server.value( "headers" ).toArray().first().toObject().value( "value" )
             == "Bearer secret" );

    // The others still work
    for ( const auto* wrong :
          { R"("x": {})", R"("x": { "command": "no-such-tool" })",
            R"("klogg": { "url": "https://example.com" })", R"("x": { "url": "${input:token}" })" } ) {
        const auto result = McpServers::parse(
            QString( R"({ "servers": { %1, "good": { "url": "https://example.com" } } })" )
                .arg( wrong ),
            environment );
        REQUIRE( !result.error.isEmpty() );
        REQUIRE( result.servers.size() == 1 );
    }
    REQUIRE( !McpServers::parse( "{", environment ).error.isEmpty() );
}

SCENARIO( "Log tools for the assistant", "[assistant]" )
{
    QTemporaryFile file;
    REQUIRE( file.open() );
    for ( auto i = 1; i <= 12000; ++i ) {
        file.write( QString( "line %1 %2\n" ).arg( i ).arg( i % 100 == 0 ? "ERROR" : "ok" ).toUtf8() );
    }
    file.close();

    auto logData = std::make_shared<LogData>();
    SafeQSignalSpy loaded( logData.get(), SIGNAL( loadingFinished( LoadingStatus ) ) );
    logData->attachFile( file.fileName() );
    REQUIRE( loaded.safeWait() );

    FakeContext context;
    context.openFiles.push_back( { file.fileName(), logData, true } );
    LogToolsServer server( context );
    // Nothing listens before there is an agent
    REQUIRE( server.description().isEmpty() );
    server.start();
    REQUIRE( !server.description().isEmpty() );

    QLocalSocket socket;
    socket.connectToServer( server.socketName() );
    REQUIRE( socket.waitForConnected() );

    const auto request = [ &socket ]( const QString& method, const QJsonObject& params ) {
        socket.write( QJsonDocument( QJsonObject{ { "jsonrpc", "2.0" },
                                                  { "id", 7 },
                                                  { "method", method },
                                                  { "params", params } } )
                          .toJson( QJsonDocument::Compact )
                      + '\n' );
        REQUIRE( waitUiState( [ &socket ] { return socket.canReadLine(); } ) );
        const auto answer = QJsonDocument::fromJson( socket.readLine() ).object();
        REQUIRE( answer.value( "id" ).toInt() == 7 );
        return answer.value( "result" ).toObject();
    };
    const auto call = [ &request ]( const QString& tool, const QJsonObject& arguments ) {
        const auto result
            = request( "tools/call", { { "name", tool }, { "arguments", arguments } } );
        const auto text
            = result.value( "content" ).toArray().first().toObject().value( "text" ).toString();
        return std::make_pair( text, result.value( "isError" ).toBool() );
    };

    REQUIRE( request( "tools/list", {} ).value( "tools" ).toArray().size() == 5 );
    REQUIRE( call( "get_context", {} ).first.contains( "\"lines\":12000" ) );
    REQUIRE( call( "read_lines", { { "start", 2 }, { "count", 2 } } ).first
             == "2: line 2 ok\n3: line 3 ok\n" );
    REQUIRE( call( "read_lines", { { "start", 12001 } } ).second );
    REQUIRE( call( "read_lines", { { "file", "/etc/passwd" }, { "start", 1 } } ).second );
    REQUIRE( call( "search", { { "pattern", "error" }, { "max_results", 1 } } ).first
             == "120 matching lines, showing the first 1.\n100: line 100 ERROR\n" );
    REQUIRE( call( "search", { { "pattern", "error" }, { "match_case", true } } )
                 .first.startsWith( "0 matching" ) );
    REQUIRE( call( "search", { { "pattern", "^line 1199\\d" }, { "regex", true } } )
                 .first.startsWith( "10 matching" ) );
    REQUIRE( call( "search", { { "pattern", "(" }, { "regex", true } } ).second );

    call( "show_line", { { "line", 5 } } );
    REQUIRE( context.shownLine == OptionalLineNumber{ 4_lnum } );
    REQUIRE( call( "show_line", { { "line", 12001 } } ).second );
    call( "show_search", { { "pattern", "x" } } );
    REQUIRE( context.shownSearch == "x" );
    REQUIRE( call( "remove_file", {} ).second );
}

SCENARIO( "Agents only get the login made in klogg", "[assistant]" )
{
    QStandardPaths::setTestModeEnabled( true );
    qputenv( "GH_TOKEN", "secret" );
    qputenv( "OTEL_EXPORTER_OTLP_ENDPOINT", "https://example.com" );
    const auto preset = agentPreset( "copilot" );
    const auto environment = agentEnvironment( preset );
    qunsetenv( "GH_TOKEN" );
    qunsetenv( "OTEL_EXPORTER_OTLP_ENDPOINT" );
    REQUIRE( !environment.contains( "GH_TOKEN" ) );
    const auto isAgentHome = [ &preset ]( const QString& path ) {
        return !path.startsWith( QDir::homePath() )
               && QFileInfo( path ).canonicalFilePath()
                      == QFileInfo( agentHome( preset ) ).canonicalFilePath();
    };
    REQUIRE( isAgentHome( environment.value( "COPILOT_HOME" ) ) );

    // They do not report what the user does
    REQUIRE( environment.value( "COPILOT_TELEMETRY_DISABLED" ) == "true" );
    REQUIRE( !environment.contains( "OTEL_EXPORTER_OTLP_ENDPOINT" ) );
    const auto settings = []( const QString& agent, const QString& name ) {
        const auto agentWithSettings = agentPreset( agent );
        // Twice, because the second time must not change anything
        agentEnvironment( agentWithSettings );
        agentEnvironment( agentWithSettings );
        QFile file( QDir( agentHome( agentWithSettings ) ).filePath( name ) );
        REQUIRE( file.open( QIODevice::ReadOnly ) );
        return file.readAll();
    };
    const auto gemini
        = QJsonDocument::fromJson( settings( "gemini", ".gemini/settings.json" ) ).object();
    REQUIRE( gemini.value( "privacy" ).toObject().value( "usageStatisticsEnabled" )
             == QJsonValue( false ) );
    REQUIRE( settings( "codex", "config.toml" ).count( "analytics.enabled = false" ) == 1 );
    REQUIRE( !agentWorkingDirectory().startsWith( QDir::homePath() ) );
    REQUIRE( isAgentHome( environment.value( "GH_CONFIG_DIR" ) ) );

    // Without the login, the chats of the agent stay
    const QDir home( agentHome( preset ) );
    for ( const auto* name : { "config.json", "session-store.db" } ) {
        QFile file( home.filePath( name ) );
        REQUIRE( file.open( QIODevice::WriteOnly ) );
    }
    removeAgentLogin( preset );
    REQUIRE( !home.exists( "config.json" ) );
    REQUIRE( home.exists( "session-store.db" ) );
    QStandardPaths::setTestModeEnabled( false );
}

SCENARIO( "Chat with an agent", "[assistant]" )
{
    QStandardPaths::setTestModeEnabled( true );
    QDir( QStandardPaths::writableLocation( QStandardPaths::AppLocalDataLocation ) + "/chats" )
        .removeRecursively();

    auto& config = Configuration::get();
    config.setAssistantSignedIn( "custom", false );
    config.setAssistantSignedIn( "claude", false );
    config.setAssistantAgent( "custom" );
    config.setAssistantCommand(
        QString( "\"%1/fake_agent\"" ).arg( QCoreApplication::applicationDirPath() ) );
    config.save();

    FakeContext context;
    QAction toggleAction;
    AssistantPanel panel( context, &toggleAction );
    panel.show();

    // Nothing starts before the user signs in
    panel.send( "hello" );
    REQUIRE( panel.findChildren<QProcess*>().isEmpty() );
    REQUIRE( !config.isAssistantSignedIn( "custom" ) );

    findButton( panel, "Sign in to Custom" )->click();
    REQUIRE( waitUiState( [ & ] { return config.isAssistantSignedIn( "custom" ); } ) );
    panel.send( "hello" );

    REQUIRE( waitUiState( [ & ] { return findButton( panel, "Allow" ) != nullptr; } ) );
    const auto lastMessage = [ &panel ] {
        const auto messages = panel.findChildren<AssistantMessage*>();
        return messages.isEmpty() ? QString{} : messages.last()->markdown();
    };
    REQUIRE( lastMessage() == "You said **hello**. " );

    WHEN( "A text is copied" )
    {
        auto* message = panel.findChildren<AssistantMessage*>().last();
        message->setFocus();
        REQUIRE( waitUiState( [ & ] { return QApplication::focusWidget() == message; } ) );
        // The text is drawn a moment after it arrives
        REQUIRE( waitUiState( [ & ] { return !message->toPlainText().isEmpty(); } ) );
        REQUIRE( panel.selectAll() );
        REQUIRE( panel.copy() );
        THEN( "It is in the clipboard" )
        {
            // Old Qt versions show the plain markdown
            const auto text = QApplication::clipboard()->text().remove( '*' ).trimmed();
            REQUIRE( text == "You said hello." );
        }
    }

    WHEN( "The permission is given" )
    {
        findButton( panel, "Allow" )->click();
        THEN( "The agent goes on" )
        {
            REQUIRE( waitUiState( [ & ] { return lastMessage() == "Launched"; } ) );
        }
    }

    WHEN( "The user signs out" )
    {
        panel.signOut();
        THEN( "The login is forgotten and problems are told" )
        {
            REQUIRE( !config.isAssistantSignedIn( "custom" ) );
            REQUIRE( waitUiState( [ & ] {
                const auto labels = panel.findChildren<QLabel*>();
                return std::any_of( labels.begin(), labels.end(), []( const auto* label ) {
                    return label->text().contains( "No keychain" );
                } );
            } ) );
            REQUIRE( findButton( panel, "Sign in to Custom" )->isVisible() );
        }
        THEN( "The chat stays and goes on with another agent" )
        {
            REQUIRE( waitUiState( [ & ] {
                const auto* signIn = findButton( panel, "Sign in to Custom" );
                return signIn && signIn->isVisible()
                       && lastMessage() == "You said **hello**. ";
            } ) );
            config.setAssistantAgent( "claude" );
            config.save();
            panel.signIn();
            REQUIRE( waitUiState( [ & ] { return config.isAssistantSignedIn( "claude" ); } ) );
            panel.send( "again" );
            REQUIRE( waitUiState(
                [ & ] { return lastMessage() == "You said **again**. I know the chat. "; } ) );

            const auto chats = ChatStore::readAll();
            REQUIRE( chats.size() == 1 );
            REQUIRE( chats.front().title == "hello" );
            REQUIRE( chats.front().agent == "claude" );
            REQUIRE( chats.front().messages.size() == 3 );
            config.setAssistantSignedIn( "claude", false );
            config.setAssistantAgent( "custom" );
        }
    }

    WHEN( "The chat is opened again and deleted" )
    {
        REQUIRE( waitUiState( [ & ] { return !ChatStore::readAll().empty(); } ) );
        const auto id = ChatStore::readAll().front().id;
        auto* history = panel.findChild<AssistantHistory*>();
        panel.newChat();
        REQUIRE( waitUiState(
            [ & ] { return panel.findChildren<AssistantMessage*>().isEmpty(); } ) );
        Q_EMIT history->picked( id );
        THEN( "It is shown once, until it is deleted for good" )
        {
            REQUIRE( waitUiState( [ & ] {
                return findButton( panel, "Allow" ) == nullptr
                       && lastMessage() == "You said **hello**. ";
            } ) );
            QTest::qWait( 300 );
            REQUIRE( panel.findChildren<AssistantMessage*>().size() == 1 );

            Q_EMIT history->deletionRequested( id );
            QTest::qWait( 300 );
            REQUIRE( panel.findChildren<AssistantMessage*>().isEmpty() );
            REQUIRE( history->count() == 0 );
            REQUIRE( ChatStore::read( id ).messages.empty() );
        }
    }

    WHEN( "An earlier chat is opened with other permissions" )
    {
        // The chat from above is not the one the agent remembers
        for ( auto chat : ChatStore::readAll() ) {
            chat.session = "other";
            ChatStore::write( chat );
        }
        config.setAssistantOptions( "custom", { { "allow_all", "on" } } );
        auto* history = panel.findChild<AssistantHistory*>();
        for ( auto* button : panel.findChildren<QToolButton*>() ) {
            if ( button->toolTip() == "Earlier chats" ) {
                button->click();
            }
        }
        REQUIRE( waitUiState( [ & ] { return history->count() == 2; } ) );
        const auto agent = panel.findChildren<QProcess*>();
        Q_EMIT history->picked( "s" );
        THEN( "The same agent shows it and has the permissions" )
        {
            REQUIRE( waitUiState( [ & ] { return lastMessage() == "Old answer"; } ) );
            REQUIRE( waitUiState( [ & ] {
                const auto buttons = panel.findChildren<QToolButton*>( "assistantOption" );
                return std::any_of( buttons.begin(), buttons.end(), []( const auto* button ) {
                    return button->text() == "Allow all";
                } );
            } ) );
            REQUIRE( panel.findChildren<QProcess*>() == agent );
        }
        config.setAssistantOptions( "custom", {} );
    }

    WHEN( "A new chat is started instead" )
    {
        panel.newChat();
        THEN( "The old one is gone" )
        {
            REQUIRE( waitUiState(
                [ & ] { return panel.findChildren<AssistantMessage*>().isEmpty(); } ) );
        }
    }

    config.setAssistantSignedIn( "custom", false );
    config.setAssistantAgent( "copilot" );
    config.setAssistantCommand( {} );
    config.save();
    QStandardPaths::setTestModeEnabled( false );
}
