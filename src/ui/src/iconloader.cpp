/*
    Sonic Visualiser
    An audio file viewer and annotation editor.
    Centre for Digital Music, Queen Mary, University of London.
    This file copyright 2007 QMUL.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License as
    published by the Free Software Foundation; either version 2 of the
    License, or (at your option) any later version.  See the file
    COPYING included with this distribution for more information.
*/

#include <QApplication>
#include <QFile>
#include <QPainter>
#include <QPixmap>
#include <QIconEngine>
#include <QStyleOption>
#include <QWidget>

#include "iconloader.h"
#include "log.h"
#include "theme.h"

#include <algorithm>
#include <array>

constexpr std::array<int, 8> IconSizes{ 0, 16 };

namespace {

// Paints a black glyph in the colors of the theme, sharp at any scale factor
class GlyphIconEngine : public QIconEngine {
  public:
    GlyphIconEngine( QImage glyph, const ThemeColors& colors )
        : glyph_( std::move( glyph ) )
        , colors_( colors )
    {
    }

    void paint( QPainter* painter, const QRect& rect, QIcon::Mode mode,
                QIcon::State state ) override
    {
        auto color = state == QIcon::On ? colors_.accent : colors_.mutedText;
        if ( mode == QIcon::Disabled ) {
            color.setAlphaF( 0.4F );
        }

        const auto side = std::min( rect.width(), rect.height() );
        QRect target( 0, 0, side, side );
        target.moveCenter( rect.center() );

        const auto size = target.size() * painter->device()->devicePixelRatioF();
        auto image = glyph_.scaled( size, Qt::KeepAspectRatio, Qt::SmoothTransformation )
                         .convertToFormat( QImage::Format_ARGB32_Premultiplied );
        {
            QPainter tint( &image );
            tint.setCompositionMode( QPainter::CompositionMode_SourceIn );
            tint.fillRect( image.rect(), color );
        }
        painter->drawImage( target, image );
    }

    QPixmap pixmap( const QSize& size, QIcon::Mode mode, QIcon::State state ) override
    {
        QPixmap result( size );
        result.fill( Qt::transparent );
        QPainter painter( &result );
        paint( &painter, QRect( {}, size ), mode, state );
        return result;
    }

    QIconEngine* clone() const override
    {
        return new GlyphIconEngine( *this );
    }

  private:
    QImage glyph_;
    ThemeColors colors_;
};

} // namespace

IconLoader::IconLoader( QWidget* widget )
    : widget_{ widget }
{
}

QIcon IconLoader::load( QString name )
{
    auto glyphName = name;
    if ( glyphName.endsWith( QLatin1String( "-16" ) ) ) {
        glyphName.chop( 3 );
    }
    QImage glyph( QString( ":/images/modern/%1.png" ).arg( glyphName ) );
    if ( !glyph.isNull() ) {
        return QIcon( new GlyphIconEngine( std::move( glyph ),
                                           ThemeColors::current() ) );
    }

    QIcon icon;
    for ( int sz : IconSizes ) {
        QPixmap pmap( loadPixmap( name, sz ) );
        if ( !pmap.isNull() )
            icon.addPixmap( pmap );
    }
    return icon;
}
bool IconLoader::shouldInvert() const
{
    QStyleOption style;
    style.initFrom( widget_ );
    auto bg = style.palette.window().color();
    bool darkBackground = ( bg.red() + bg.green() + bg.blue() <= 384 );
    return darkBackground;
}

bool IconLoader::shouldAutoInvert( QString /*name*/ ) const
{
    return true;
}

QPixmap IconLoader::loadPixmap( QString name, int size ) const
{
    bool invert = shouldInvert();
    QString nonScalableName;
    QPixmap pmap;
    // attempt to load a pixmap with the right size and inversion
    nonScalableName = makeNonScalableFilename( name, size, invert );
    pmap = QPixmap( nonScalableName );
    if ( pmap.isNull() && invert ) {
        // if that failed, and we were asking for an inverted pixmap,
        // that may mean we don't have an inverted version of it. We
        // could either auto-invert or use the uninverted version
        nonScalableName = makeNonScalableFilename( name, size, false );
        pmap = QPixmap( nonScalableName );

        if ( !pmap.isNull() && shouldAutoInvert( name ) ) {
            pmap = invertPixmap( pmap );
        }
    }
    return pmap;
}

QString IconLoader::makeNonScalableFilename( QString name, int size, bool invert ) const
{
    if ( invert ) {
        if ( size == 0 ) {
            return QString( ":/images/%1_inverse.png" ).arg( name );
        }
        else {
            return QString( ":/images/%1-%2_inverse.png" ).arg( name ).arg( size );
        }
    }
    else {
        if ( size == 0 ) {
            return QString( ":/images/%1.png" ).arg( name );
        }
        else {
            return QString( ":/images/%1-%2.png" ).arg( name ).arg( size );
        }
    }
}

QPixmap IconLoader::invertPixmap( QPixmap pmap ) const
{
    // No suitable inverted icon found for black background; try to
    // auto-invert the default one
    QImage img = pmap.toImage().convertToFormat( QImage::Format_ARGB32 );
    for ( int y = 0; y < img.height(); ++y ) {
        for ( int x = 0; x < img.width(); ++x ) {
            QRgb rgba = img.pixel( x, y );
            QColor colour = QColor( qRed( rgba ), qGreen( rgba ), qBlue( rgba ), qAlpha( rgba ) );
            int alpha = colour.alpha();
            if ( colour.saturation() < 5 && colour.alpha() > 10 ) {
                colour.setHsv( colour.hue(), colour.saturation(), 255 - colour.value() );
                colour.setAlpha( alpha );
                img.setPixel( x, y, colour.rgba() );
            }
        }
    }
    pmap = QPixmap::fromImage( img );
    return pmap;
}