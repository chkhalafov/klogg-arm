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

#include <vector>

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
};

// The last preset is the custom one, with an empty command
const std::vector<AgentPreset>& agentPresets();
const AgentPreset& agentPreset( const QString& id );

// Applications started from the macOS Dock do not get the PATH of the shell, so
// the usual places for command line tools are added.
QProcessEnvironment agentEnvironment();

// Splits a command line and finds its program in the PATH of the environment.
// The result is empty when there is no such program.
QStringList resolveAgentCommand( const QString& command, const QProcessEnvironment& environment );

#endif
