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

#ifndef KLOGG_AGENTCOMMAND_H
#define KLOGG_AGENTCOMMAND_H

#include <map>
#include <vector>

#include <QByteArray>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

// AI agent which speaks the Agent Client Protocol on its standard input and output.
// Signing in and talking to the model is the job of the agent, not of klogg.
struct AgentPreset {
    QString id;
    QString name;
    QString command;
    QString installHint;

    // Variables which set where the agent keeps its settings and its login
    QStringList homeVariables;
    // Variables with keys which the agent would use without a login
    QStringList keyVariables;
    // Arguments to add to the login commands of the agent, by the id of the login method
    std::map<QString, QStringList> loginArguments;
    // Files in the home folder which hold the login, and no chats
    QStringList loginFiles;
    // File in the home folder with settings which keep the agent from reporting its use,
    // either as JSON to merge or as text to put first
    QString settingsFile;
    QJsonObject settings;
    QByteArray settingsText;
};

// The last preset is the custom one, with an empty command
const std::vector<AgentPreset>& agentPresets();
const AgentPreset& agentPreset( const QString& id );

// Applications started from the macOS Dock do not get the PATH of the shell, so
// the usual places for command line tools are added.
QProcessEnvironment agentEnvironment();

// Folder of klogg with the login and the settings of an agent
QString agentHome( const AgentPreset& preset );
// Also for agents which cannot log out. Keeps their chats.
void removeAgentLogin( const AgentPreset& preset );
// Agents tell the model where they work, so the path does not contain the name of the user
QString agentWorkingDirectory();

// Environment in which the agent only knows the login made in klogg. The logins of
// other applications are left alone, both when signing in and when signing out.
QProcessEnvironment agentEnvironment( const AgentPreset& preset );

// Splits a command line and finds its program in the PATH of the environment.
// The result is empty when there is no such program.
QStringList resolveAgentCommand( const QString& command, const QProcessEnvironment& environment );

#endif
