/*
 * Copyright (C) 2021 Anton Filimonov and other contributors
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

#include <catch2/catch.hpp>

#include <string>
#include <variant>
#include <vector>

#include "hsregularexpression.h"
#include "regularexpression.h"

SCENARIO( "Pattern matcher in boolean mode", "[patternmatcher]" )
{
    std::string_view matchLine = "\"This\" is matching pattern";

    WHEN( "Using single pattern" )
    {
        RegularExpression expression(
            RegularExpressionPattern( "\"matching\"", false, false, true, true ) );
        const auto matcher = expression.createMatcher();
        REQUIRE( matcher->hasMatch( matchLine ) );
    }

    WHEN( "Using complex pattern" )
    {
        RegularExpression expression(
            RegularExpressionPattern( "\"not_match\" | \"match\"", false, false, true, true ) );
        const auto matcher = expression.createMatcher();
        REQUIRE( matcher->hasMatch( matchLine ) );
    }

    WHEN( "Using complex pattern with ()" )
    {
        RegularExpression expression( RegularExpressionPattern(
            "(\"not_match\" | \"match\") & !(\"pattern\")", false, false, true, false ) );
        const auto matcher = expression.createMatcher();
        REQUIRE_FALSE( matcher->hasMatch( matchLine ) );
    }

    WHEN( "Using pattern with escaped quotes" )
    {
        RegularExpression expression(
            RegularExpressionPattern( "\"\\\"This\\\"\"", false, false, true, false ) );
        const auto matcher = expression.createMatcher();
        REQUIRE( matcher->hasMatch( matchLine ) );
    }

    WHEN( "Using pattern with not matched quotes" )
    {
        RegularExpression expression(
            RegularExpressionPattern( "\"not_match\" | \"match", false, false, true, false ) );

        REQUIRE_FALSE( expression.isValid() );
    }
}

#ifdef KLOGG_HAS_HS
SCENARIO( "Vectorized regex engine gives same results as Qt engine", "[patternmatcher]" )
{
    const std::vector<QString> patterns = {
        "needle",
        "NeEdLe",
        "x|y|needle",
        "n[a-e]{2}dle",
        "needle.*tail",
        "head.*needle",
        "[0-9]{3}-[0-9]{4}",
        "^needle",
        "needle$",
        "[^a-z .]",
    };

    // Place tokens at different offsets to cover all alignments and block boundaries
    std::vector<std::string> lines = { "", "needle", "tail" };
    for ( auto offset = 0u; offset < 80u; ++offset ) {
        const std::string filler( offset, '.' );
        lines.push_back( filler + "needle" );
        lines.push_back( filler + " needle " + filler );
        lines.push_back( filler + "needl" + filler );
        lines.push_back( "head" + filler + "needle" + filler + "tail" );
        lines.push_back( filler + "555-1234" + filler );
        lines.push_back( filler + "555-123" + filler );
    }

    klogg::vector<RegularExpressionPattern> allPatterns;
    for ( const auto isCaseSensitive : { true, false } ) {
        for ( const auto& pattern : patterns ) {
            allPatterns.emplace_back( pattern, isCaseSensitive, false, false, false );
        }
    }

    WHEN( "Matching patterns one by one" )
    {
        for ( const auto& pattern : allPatterns ) {
            const auto matcher = HsRegularExpression( pattern ).createMatcher();

            // Silent fallback to Qt engine means that SIMD support was not detected
            const auto* hsMatcher = std::get_if<HsSingleMatcher>( &matcher );
            REQUIRE( hsMatcher != nullptr );

            const DefaultRegularExpressionMatcher qtMatcher( { pattern } );
            for ( const auto& line : lines ) {
                CAPTURE( pattern.pattern.toStdString(), pattern.isCaseSensitive, line );
                REQUIRE( hsMatcher->match( line ) == qtMatcher.match( line ) );
            }
        }
    }

    WHEN( "Matching all patterns at once" )
    {
        const auto matcher = HsRegularExpression( allPatterns ).createMatcher();
        const auto* hsMatcher = std::get_if<HsMultiMatcher>( &matcher );
        REQUIRE( hsMatcher != nullptr );

        const DefaultRegularExpressionMatcher qtMatcher( allPatterns );
        for ( const auto& line : lines ) {
            CAPTURE( line );
            REQUIRE( hsMatcher->match( line ) == qtMatcher.match( line ) );
        }
    }
}
#endif
