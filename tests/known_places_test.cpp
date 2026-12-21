#include <algorithm>
#include <string>
#include <vector>

#include "cata_catch.h"
#include "coordinates.h"
#include "game_constants.h"
#include "known_places.h"
#include "omdata.h"
#include "overmap.h"
#include "overmapbuffer.h"
#include "point.h"
#include "type_id.h"

static const oter_str_id oter_cathedral_1_SW_north( "cathedral_1_SW_north" );
static const oter_str_id oter_field( "field" );
static const oter_str_id oter_forest( "forest" );

static void see( const tripoint_abs_omt &p, const oter_str_id &ter, const om_vision_level vision )
{
    overmap_buffer.ter_set( p, ter.id() );
    overmap_buffer.set_seen( p, vision );
}

TEST_CASE( "known_place_wording", "[accessibility][known_places]" )
{
    const tripoint_abs_omt from( 100, 100, 0 );
    CHECK( describe_known_place( { "house", 14, from + point( 0, -3 ) }, from ) ==
           "house, 14 seen, nearest 3 north" );
    CHECK( describe_known_place( { "hospital", 1, from + point( 0, 12 ) }, from ) ==
           "hospital, 12 south" );
    CHECK( describe_known_place( { "road", 2, from }, from ) == "road, 2 seen, nearest here" );
}

TEST_CASE( "known_places_lists_only_what_was_seen", "[accessibility][known_places]" )
{
    overmap_buffer.clear();
    // Nothing is seen this high up unless the test says so.
    const tripoint_abs_omt from( OMAPX / 2, OMAPY / 2, OVERMAP_HEIGHT );
    const int radius = 10;
    REQUIRE( overmap_buffer.seen( from ) == om_vision_level::unseen );

    see( from + point( 5, 0 ), oter_field, om_vision_level::full );
    see( from + point( -2, 0 ), oter_field, om_vision_level::full );
    see( from + point( 0, 4 ), oter_forest, om_vision_level::full );
    see( from + point::north, oter_cathedral_1_SW_north, om_vision_level::unseen );
    see( from + point( radius + 1, 0 ), oter_cathedral_1_SW_north, om_vision_level::full );

    const std::vector<known_place> places = find_known_places( from, radius );
    REQUIRE( places.size() == 2 );
    CHECK( places[0].name == oter_field->get_name( om_vision_level::full ) );
    CHECK( places[0].count == 2 );
    CHECK( places[0].nearest == from + point( -2, 0 ) );
    CHECK( places[1].name == oter_forest->get_name( om_vision_level::full ) );
    CHECK( places[1].count == 1 );
    overmap_buffer.clear();
}

TEST_CASE( "known_places_uses_the_name_the_map_shows", "[accessibility][known_places]" )
{
    overmap_buffer.clear();
    const tripoint_abs_omt from( OMAPX / 2, OMAPY / 2, OVERMAP_HEIGHT );
    const std::string full = oter_cathedral_1_SW_north->get_name( om_vision_level::full );
    const std::string vague = oter_cathedral_1_SW_north->get_name( om_vision_level::vague );
    REQUIRE( full != vague );

    see( from + point::east, oter_cathedral_1_SW_north, om_vision_level::vague );

    const std::vector<known_place> places = find_known_places( from, 2 );
    REQUIRE( places.size() == 1 );
    CHECK( places[0].name == vague );
    overmap_buffer.clear();
}
