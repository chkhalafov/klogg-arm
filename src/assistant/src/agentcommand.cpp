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

#include "agentcommand.h"

#include <algorithm>

#include <QDir>
#include <QStandardPaths>

namespace {
// QProcess::splitCommand is only there since Qt 5.15
QStringList splitCommand( const QString& command )
{
    QStringList parts;
    QString part;
    auto isQuoted = false;
    auto hasPart = false;
    for ( const auto& symbol : command ) {
        if ( symbol == '"' ) {
            isQuoted = !isQuoted;
            hasPart = true;
        }
        else if ( symbol.isSpace() && !isQuoted ) {
            if ( hasPart ) {
                parts << part;
            }
            part.clear();
            hasPart = false;
        }
        else {
            part.append( symbol );
            hasPart = true;
        }
    }
    if ( hasPart ) {
        parts << part;
    }
    return parts;
}
} // namespace

const std::vector<AgentPreset>& agentPresets()
{
    // The log tools of klogg only read, so they need no confirmation. An assistant
    // for reading logs has no business in running commands or changing files.
    static const std::vector<AgentPreset> presets{
        { "copilot", "GitHub Copilot",
          "copilot --acp --allow-tool=klogg --deny-tool=shell --deny-tool=write",
          "npm install -g @github/copilot" },
        { "claude", "Claude", "npx -y @agentclientprotocol/claude-agent-acp",
          "brew install node" },
        { "codex", "OpenAI Codex", "npx -y @agentclientprotocol/codex-acp", "brew install node" },
        { "gemini", "Gemini", "gemini --acp", "npm install -g @google/gemini-cli" },
        { "custom", "Custom", {}, {} },
    };
    return presets;
}

const AgentPreset& agentPreset( const QString& id )
{
    const auto& presets = agentPresets();
    const auto preset = std::find_if( presets.begin(), presets.end(),
                                      [ &id ]( const auto& p ) { return p.id == id; } );
    return preset != presets.end() ? *preset : presets.front();
}

QProcessEnvironment agentEnvironment()
{
    auto environment = QProcessEnvironment::systemEnvironment();
    auto paths = environment.value( "PATH" ).split( QDir::listSeparator() );

#ifndef Q_OS_WIN
    const auto home = QDir::homePath();
    QStringList candidates{ home + "/.local/bin", home + "/.npm-global/bin", home + "/.volta/bin",
                            "/opt/homebrew/bin", "/usr/local/bin" };

    const QDir nvm( home + "/.nvm/versions/node" );
    auto versions = nvm.entryList( QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time );
    for ( const auto& version : versions ) {
        candidates << nvm.filePath( version + "/bin" );
    }

    for ( const auto& candidate : candidates ) {
        if ( !paths.contains( candidate ) && QDir( candidate ).exists() ) {
            paths << candidate;
        }
    }
#endif

    environment.insert( "PATH", paths.join( QDir::listSeparator() ) );
    return environment;
}

QStringList resolveAgentCommand( const QString& command, const QProcessEnvironment& environment )
{
    auto parts = splitCommand( command );
    if ( parts.isEmpty() ) {
        return {};
    }

    const auto paths = environment.value( "PATH" ).split( QDir::listSeparator() );
    const auto program = QStandardPaths::findExecutable( parts.front(), paths );
    if ( program.isEmpty() ) {
        return {};
    }
    parts.front() = program;
    return parts;
}
