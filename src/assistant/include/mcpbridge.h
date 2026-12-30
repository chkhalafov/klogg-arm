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

#ifndef KLOGG_MCPBRIDGE_H
#define KLOGG_MCPBRIDGE_H

// Agents start MCP servers as processes and talk to their standard input and
// output. klogg starts itself in this mode to connect an agent to the window
// which is already running.
constexpr const char* McpBridgeOption = "--mcp-bridge";

int runMcpBridge( int argc, char* argv[] );

#endif
