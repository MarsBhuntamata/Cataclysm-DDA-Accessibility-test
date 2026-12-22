#pragma once
#ifndef CATA_SRC_KNOWN_PLACES_H
#define CATA_SRC_KNOWN_PLACES_H

#include <optional>
#include <string>
#include <vector>

#include "coordinates.h"

/// One kind of place the player has seen on the overmap.
struct known_place {
    /// The name the overmap shows, at the detail the player saw it in.
    std::string name;
    int count = 0;
    tripoint_abs_omt nearest;
};

/// The kinds of place seen on the z-level of @p from, nearest first.
///
/// The overmap search turned around: that needs a name typed, and this says which
/// names there are.  It counts only seen tiles, so nothing unexplored is revealed.
std::vector<known_place> find_known_places( const tripoint_abs_omt &from, int radius );

/// "house, 14 seen, nearest 3 northeast"
std::string describe_known_place( const known_place &place, const tripoint_abs_omt &from );

/// Let the player pick a kind of place.  Returns the nearest one, if any was picked.
std::optional<tripoint_abs_omt> choose_known_place( const tripoint_abs_omt &from, int radius );

#endif // CATA_SRC_KNOWN_PLACES_H
