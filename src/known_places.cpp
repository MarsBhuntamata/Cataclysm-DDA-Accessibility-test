#include "known_places.h"

#include <algorithm>
#include <unordered_map>

#include "line.h"
#include "map_iterator.h"
#include "omdata.h"
#include "output.h"
#include "overmap.h"
#include "overmapbuffer.h"
#include "string_formatter.h"
#include "translations.h"
#include "uilist.h"

std::vector<known_place> find_known_places( const tripoint_abs_omt &from, const int radius )
{
    std::unordered_map<std::string, known_place> by_name;
    // Limit each query to the immediately surrounding overmap neighborhood.\n    // Large radius searches load many saved overmaps and can exhaust RAM.\n    const int safe_radius = std::min( radius, 48 );\n    for( const tripoint_abs_omt &p : points_in_radius( from, safe_radius ) ) {
        const overmap_with_local_coords om_loc = overmap_buffer.get_existing_om_global( p );
        if( !om_loc ) {
            continue;
        }
        const om_vision_level vision = om_loc.om->seen( om_loc.local );
        if( vision == om_vision_level::unseen ) {
            continue;
        }
        const std::string name = om_loc.om->ter( om_loc.local )->get_name( vision );
        known_place &place = by_name[name];
        if( place.count == 0 || rl_dist( from, p ) < rl_dist( from, place.nearest ) ) {
            place.nearest = p;
        }
        place.name = name;
        ++place.count;
    }

    std::vector<known_place> places;
    places.reserve( by_name.size() );
    for( const auto &entry : by_name ) {
        places.push_back( entry.second );
    }
    std::sort( places.begin(), places.end(),
    [&from]( const known_place & lhs, const known_place & rhs ) {
        const int lhs_dist = rl_dist( from, lhs.nearest );
        const int rhs_dist = rl_dist( from, rhs.nearest );
        return lhs_dist != rhs_dist ? lhs_dist < rhs_dist : lhs.name < rhs.name;
    } );
    return places;
}

std::string describe_known_place( const known_place &place, const tripoint_abs_omt &from )
{
    const std::string where = place.nearest == from ? _( "here" ) :
                              string_format( _( "%d %s" ), rl_dist( from, place.nearest ),
                                      direction_name( direction_from( from, place.nearest ) ) );
    if( place.count == 1 ) {
        return string_format( _( "%s, %s" ), place.name, where );
    }
    return string_format( _( "%s, %d seen, nearest %s" ), place.name, place.count, where );
}

std::optional<tripoint_abs_omt> choose_known_place( const tripoint_abs_omt &from, const int radius )
{
    const std::vector<known_place> places = find_known_places( from, radius );
    if( places.empty() ) {
        popup( _( "You have not seen any places on this level." ) );
        return std::nullopt;
    }

    uilist menu;
    menu.title = _( "Known places, nearest first" );
    for( size_t i = 0; i < places.size(); ++i ) {
        menu.addentry( static_cast<int>( i ), true, 0, describe_known_place( places[i], from ) );
    }
    menu.query();
    if( menu.ret < 0 ) {
        return std::nullopt;
    }
    return places[menu.ret].nearest;
}
