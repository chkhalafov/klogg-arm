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

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
constexpr auto True = "true";
constexpr auto One = "1";

// Switches off what agents report about their use and their errors, and their updates.
// Set for every agent, so that this also holds for custom commands.
const std::vector<std::pair<QString, QString>>& privateEnvironment()
{
    static const std::vector<std::pair<QString, QString>> variables{
        { "DO_NOT_TRACK", One },
        // GitHub Copilot
        { "COPILOT_TELEMETRY_DISABLED", True },
        { "COPILOT_AUTO_UPDATE", "false" },
        // Claude
        { "CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC", One },
        { "CLAUDE_CODE_DISABLE_OFFICIAL_MARKETPLACE_AUTOINSTALL", One },
        { "DISABLE_TELEMETRY", One },
        { "DISABLE_ERROR_REPORTING", One },
        { "DISABLE_FEEDBACK_COMMAND", One },
        { "DISABLE_AUTOUPDATER", One },
        // Gemini
        { "GEMINI_TELEMETRY_ENABLED", "false" },
    };
    return variables;
}

// Exporters of usage data which are set up for other applications
bool isExporterVariable( const QString& name )
{
    return name.startsWith( "OTEL_" ) || name.startsWith( "COPILOT_OTEL_" )
           || name.startsWith( "GEMINI_TELEMETRY_" ) || name == "CLAUDE_CODE_ENABLE_TELEMETRY";
}

QJsonObject merged( QJsonObject base, const QJsonObject& changes )
{
    for ( auto it = changes.begin(); it != changes.end(); ++it ) {
        base[ it.key() ] = it.value().isObject()
                               ? QJsonValue( merged( base.value( it.key() ).toObject(),
                                                    it.value().toObject() ) )
                               : QJsonValue( it.value() );
    }
    return base;
}

// Folder whose path does not contain the name of the user, empty if there cannot be one
QString ownTemporaryFolder( const QString& name )
{
    const QFileInfo home( QDir::homePath() );
    const auto path = QDir::tempPath() + '/' + name + '-' + QString::number( home.ownerId() );
    if ( path.startsWith( QDir::homePath() ) ) {
        return {};
    }

    // Everyone may write to the folder for temporary files on some systems
    QDir().mkdir( path );
    const QFileInfo folder( path );
    const auto isOwn = folder.isDir() && !folder.isSymLink() && folder.ownerId() == home.ownerId();
    const auto isPrivate = isOwn
                           && QFile::setPermissions( path, QFile::ReadOwner | QFile::WriteOwner
                                                               | QFile::ExeOwner );
    return isPrivate ? path : QString{};
}

// Copilot tells the model the path of its home folder, so it gets a link to it
QString namelessPath( const AgentPreset& preset )
{
    const auto home = agentHome( preset );
#ifndef Q_OS_WIN
    const auto folder = ownTemporaryFolder( "klogg-agents" );
    if ( preset.id == QLatin1String( "copilot" ) && !folder.isEmpty() ) {
        // By the target, because the portable klogg has a home folder of its own
        const auto id = QCryptographicHash::hash( home.toUtf8(), QCryptographicHash::Sha256 )
                            .toHex()
                            .left( 12 );
        const auto link = folder + '/' + QString::fromLatin1( id );
        if ( QFileInfo( link ).symLinkTarget() != home ) {
            QFile::remove( link );
            QFile::link( home, link );
        }
        if ( QFileInfo( link ).symLinkTarget() == home ) {
            return link;
        }
    }
#endif
    return home;
}

// Some agents only read this from their settings
void writePrivateSettings( const AgentPreset& preset )
{
    if ( preset.settingsFile.isEmpty() ) {
        return;
    }
    const auto path = QDir( agentHome( preset ) ).filePath( preset.settingsFile );
    QByteArray current;
    if ( QFile file( path ); file.open( QIODevice::ReadOnly ) ) {
        current = file.readAll();
    }

    auto wanted = current;
    if ( !preset.settings.isEmpty() ) {
        const auto settings = QJsonDocument::fromJson( current ).object();
        const auto changed = merged( settings, preset.settings );
        if ( changed != settings ) {
            wanted = QJsonDocument( changed ).toJson();
        }
    }
    else if ( !current.contains( preset.settingsText ) ) {
        // First, because the keys would belong to a table otherwise
        wanted = preset.settingsText + current;
    }

    if ( wanted != current ) {
        QDir().mkpath( QFileInfo( path ).path() );
        QSaveFile file( path );
        if ( file.open( QIODevice::WriteOnly ) ) {
            file.setPermissions( QFile::ReadOwner | QFile::WriteOwner );
            file.write( wanted );
            file.commit();
        }
    }
}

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
    // The log tools of klogg only read, so they need no confirmation. The agent asks
    // before everything else, such as commands, unless the user allows all. Web pages stay
    // closed even then, and nothing about the user is kept at GitHub or read from there.
    static const std::vector<AgentPreset> presets{
        { "copilot", "GitHub Copilot",
          "copilot --acp --allow-tool=klogg --deny-tool=url --disable-builtin-mcps "
          "--excluded-tools=web_fetch,store_memory,vote_memory", "npm install -g @github/copilot",
          // Copilot also takes the login of the GitHub CLI, if it finds one
          { "COPILOT_HOME", "GH_CONFIG_DIR" },
          { "COPILOT_GITHUB_TOKEN", "GH_TOKEN", "GITHUB_TOKEN" },
          // Without the code GitHub lets a known application in without asking
          { { "copilot-login", { "--device-code" } } },
          { "config.json" },
          "settings.json",
          { { "memory", false }, { "remoteExport", false }, { "autoUpdate", false } },
          {} },
        { "claude", "Claude", "claude-agent-acp",
          "npm install -g @agentclientprotocol/claude-agent-acp",
          { "CLAUDE_CONFIG_DIR" },
          { "ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "CLAUDE_CODE_OAUTH_TOKEN" },
          { { "claude-login", { "auth", "login", "--claudeai" } } },
          { ".credentials.json" },
          {},
          {},
          {} },
        { "codex", "OpenAI Codex", "codex-acp",
          "npm install -g @agentclientprotocol/codex-acp",
          { "CODEX_HOME" },
          { "OPENAI_API_KEY", "CODEX_API_KEY" },
          {},
          { "auth.json" },
          "config.toml",
          {},
          "analytics.enabled = false\nfeedback.enabled = false\n"
          "check_for_update_on_startup = false\n"
          // Connects to GitHub, which is not the provider of Codex
          "features.plugins = false\n" },
        { "gemini", "Gemini", "gemini --acp", "npm install -g @google/gemini-cli",
          { "GEMINI_CLI_HOME" },
          { "GEMINI_API_KEY", "GOOGLE_API_KEY", "GOOGLE_GENAI_USE_GCA",
            "GOOGLE_GENAI_USE_VERTEXAI" },
          {},
          { ".gemini/oauth_creds.json", ".gemini/gemini-credentials.json",
            ".gemini/google_accounts.json" },
          ".gemini/settings.json",
          { { "privacy", QJsonObject{ { "usageStatisticsEnabled", false } } },
            { "telemetry", QJsonObject{ { "enabled", false } } },
            { "general", QJsonObject{ { "enableAutoUpdate", false },
                                      { "enableAutoUpdateNotification", false } } } },
          {} },
        { "custom", "Custom", {}, {}, {}, {}, {}, {}, {}, {}, {} },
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

QString agentHome( const AgentPreset& preset )
{
    return QStandardPaths::writableLocation( QStandardPaths::AppLocalDataLocation ) + "/agents/"
           + preset.id;
}

void removeAgentLogin( const AgentPreset& preset )
{
    const QDir home( agentHome( preset ) );
    for ( const auto& file : preset.loginFiles ) {
        QFile::remove( home.filePath( file ) );
    }
}

QProcessEnvironment agentEnvironment( const AgentPreset& preset )
{
    auto environment = agentEnvironment();
    for ( const auto& variable : environment.keys() ) {
        if ( isExporterVariable( variable ) ) {
            environment.remove( variable );
        }
    }
    for ( const auto& [ name, value ] : privateEnvironment() ) {
        environment.insert( name, value );
    }
    for ( const auto& variable : preset.keyVariables ) {
        environment.remove( variable );
    }
    if ( !preset.homeVariables.isEmpty() ) {
        const auto home = agentHome( preset );
        QDir().mkpath( home );
        const auto path = namelessPath( preset );
        for ( const auto& variable : preset.homeVariables ) {
            environment.insert( variable, path );
        }
        writePrivateSettings( preset );
    }
    return environment;
}

QString agentWorkingDirectory()
{
    const auto folder = ownTemporaryFolder( "klogg-assistant" );
    if ( !folder.isEmpty() ) {
        return folder;
    }
    const auto fallback
        = QStandardPaths::writableLocation( QStandardPaths::AppLocalDataLocation ) + "/assistant";
    QDir().mkpath( fallback );
    return fallback;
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
