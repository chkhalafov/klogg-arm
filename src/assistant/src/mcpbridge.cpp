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

#include "mcpbridge.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <thread>

#include <QCoreApplication>
#include <QLocalSocket>

int runMcpBridge( int argc, char* argv[] )
{
    if ( argc < 3 ) {
        return EXIT_FAILURE;
    }

    QCoreApplication app( argc, argv );

    QLocalSocket socket;
    QObject::connect( &socket, &QLocalSocket::readyRead, &app, [ &socket ] {
        const auto data = socket.readAll();
        std::fwrite( data.constData(), 1, static_cast<size_t>( data.size() ), stdout );
        std::fflush( stdout );
    } );
    socket.connectToServer( QString::fromLocal8Bit( argv[ 2 ] ) );
    if ( !socket.waitForConnected( 5000 ) ) {
        std::cerr << "klogg is not running\n";
        return EXIT_FAILURE;
    }
    // The reader is blocked in a system call, there is no clean way to stop it
    QObject::connect( &socket, &QLocalSocket::disconnected, &app,
                      [] { std::_Exit( EXIT_SUCCESS ); } );

    std::thread reader( [ &socket ] {
        std::string line;
        while ( std::getline( std::cin, line ) ) {
            line.push_back( '\n' );
            QMetaObject::invokeMethod(
                &socket,
                [ &socket, data = QByteArray::fromStdString( line ) ] { socket.write( data ); },
                Qt::QueuedConnection );
        }
        QMetaObject::invokeMethod( &socket, [ &socket ] { socket.disconnectFromServer(); },
                                   Qt::QueuedConnection );
    } );
    reader.detach();

    return app.exec();
}
