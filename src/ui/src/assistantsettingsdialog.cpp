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

#include "assistantsettingsdialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QVBoxLayout>

#include "agentcommand.h"
#include "configuration.h"
#include "mcpservers.h"

AssistantSettingsDialog::AssistantSettingsDialog( QWidget* parent )
    : QDialog( parent )
    , agent_( new QComboBox )
    , command_( new QLineEdit )
    , mcpServers_( new QPlainTextEdit )
    , error_( new QLabel )
{
    setWindowTitle( tr( "Assistant settings" ) );

    const auto addHint = []( const QString& text ) {
        auto* label = new QLabel( text );
        label->setObjectName( "assistantHint" );
        label->setWordWrap( true );
        return label;
    };

    for ( const auto& preset : agentPresets() ) {
        agent_->addItem( preset.name, preset.id );
    }
    command_->setClearButtonEnabled( true );

    mcpServers_->setFont( QFontDatabase::systemFont( QFontDatabase::FixedFont ) );
    mcpServers_->setMinimumHeight( 170 );
    mcpServers_->setPlaceholderText( R"({
  "mcpServers": {
    "jira": { "url": "https://example.com/mcp" },
    "files": { "command": "npx", "args": [ "-y", "some-mcp-server" ] }
  }
})" );

    error_->setObjectName( "assistantError" );
    error_->setWordWrap( true );
    error_->hide();

    auto* buttons = new QDialogButtonBox( QDialogButtonBox::Ok | QDialogButtonBox::Cancel );
    connect( buttons, &QDialogButtonBox::accepted, this, &QDialog::accept );
    connect( buttons, &QDialogButtonBox::rejected, this, &QDialog::reject );

    auto* layout = new QVBoxLayout( this );
    layout->addWidget( new QLabel( tr( "AI agent" ) ) );
    layout->addWidget( agent_ );
    layout->addWidget( new QLabel( tr( "Command" ) ) );
    layout->addWidget( command_ );
    layout->addWidget( addHint( tr( "Any program which speaks the Agent Client Protocol. "
                                    "Clear the field to go back to the default." ) ) );
    layout->addSpacing( 8 );
    layout->addWidget( new QLabel( tr( "MCP servers" ) ) );
    layout->addWidget( mcpServers_, 1 );
    layout->addWidget( addHint(
        tr( "Uses the same JSON as other applications. It is saved as plain text, so keep "
            "passwords and tokens out of it where you can. Servers set up in the agent "
            "itself work too." ) ) );
    layout->addWidget( error_ );
    layout->addWidget( buttons );
    resize( 560, 520 );

    const auto& config = Configuration::getSynced();
    agent_->setCurrentIndex( std::max( 0, agent_->findData( config.assistantAgent() ) ) );
    showPreset();
    if ( !config.assistantCommand().isEmpty() ) {
        command_->setText( config.assistantCommand() );
    }
    mcpServers_->setPlainText( config.assistantMcpServers() );

    connect( agent_, QOverload<int>::of( &QComboBox::currentIndexChanged ), this,
             [ this ] { showPreset(); } );
}

void AssistantSettingsDialog::showPreset()
{
    command_->setText( agentPreset( agent_->currentData().toString() ).command );
}

void AssistantSettingsDialog::accept()
{
    const auto preset = agentPreset( agent_->currentData().toString() );
    const auto command = command_->text().trimmed();

    auto error = McpServers::parse( mcpServers_->toPlainText(), agentEnvironment() ).error;
    if ( command.isEmpty() && preset.command.isEmpty() ) {
        error = tr( "Enter the command of the agent." );
    }
    error_->setText( error );
    error_->setVisible( !error.isEmpty() );
    if ( !error.isEmpty() ) {
        return;
    }

    auto& config = Configuration::get();
    config.setAssistantAgent( preset.id );
    // Only what differs is saved, so that later versions can improve the defaults
    config.setAssistantCommand( command == preset.command ? QString{} : command );
    config.setAssistantMcpServers( mcpServers_->toPlainText() );
    config.save();
    QDialog::accept();
}
