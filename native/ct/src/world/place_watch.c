/* place_watch.c: watching whether the leader stands on an exit or on a place where something starts. */
#include "world/world_map.h"
#include "world/world_people.h"

static void stand_on_nothing(void)
{
    world_map.exit_found = NOTHING_FOUND;
    world_map.event_found = NOTHING_FOUND;
    world_map.mark_found = NOTHING_FOUND;
}

/*
 * @routine C2:32CD WorldFindPlacesAtTile
 *
 * WHAT IT DOES: Looks which exit, which event and which mark are at the leader's place. Those that scripts have
 * switched off do not count.
 */
static void find_places(void)
{
    enum { BIG_TILE = 16 };
    const WorldRecord *record = world_record();
    unsigned x = game.travel.walkers[0].x / BIG_TILE, y = game.travel.walkers[0].y / BIG_TILE;

    /* The original comparison masks the packed place with $3F7F. Only the low six bits of the
       row locate it on the map. Denadoro Mountains, for example, has row $E4 for $24. */
    stand_on_nothing();
    for (unsigned n = 0; n < record->exits && world_map.exit_found == NOTHING_FOUND; n++) {
        const WorldExit *way_out = &world_map.exits[n];

        if (way_out->on && way_out->x == x && way_out->y % WORLD_BIG_ROWS == y) {
            world_map.exit_found = (s16)n;
        }
    }
    for (unsigned n = 0; n < record->events && world_map.event_found == NOTHING_FOUND; n++) {
        const WorldEvent *event = &world_map.events[n];

        if (event->on && event->x == x && event->y % WORLD_BIG_ROWS == y) {
            world_map.event_found = (s16)n;
        }
    }
    for (unsigned n = 0; n < record->marks && world_map.mark_found == NOTHING_FOUND; n++) {
        const WorldMark *mark = &world_map.marks[n];

        if (mark->on && mark->x == x && mark->y % WORLD_BIG_ROWS == y) {
            world_map.mark_found = (s16)n;
        }
    }
}

/*
 * @routine C2:3279 WorldPlaceWatchWalking
 *
 * WHAT IT DOES: While the player leads: when the leader has reached a marked tile, looks what is there and does what it
 * says. While the leader is on none, nothing counts and no name is shown.
 */
static void watch_walking(void)
{
    if ((game.travel.place_signs & SIGN_LOOK) != 0) {
        game.travel.place_signs &= (u8)~SIGN_LOOK;
        find_places();
        WorldPlaceTriggersRun();
    }
    if ((game.travel.place_signs & SIGN_ON_MARK) == 0) {
        world_map.place_name = 0;
        stand_on_nothing();
    }
}

/*
 * @routine C2:3264 WorldPlaceWatchRun
 * @routine C2:32B7 WorldPlaceWatchScript
 *
 * WHAT IT DOES: A frame of the watch for exits and places. While a script leads the party it gives the pad back once
 * the script is over.
 *
 * HOW: Who leads now is noted, so that the others see in the next frame that it has changed.
 */
bool WorldPlaceWatchRun(WorldObject *object)
{
    (void)object;
    game.travel.guidance_before = game.travel.guidance;
    if (game.travel.guidance == LED_BY_PAD) {
        watch_walking();
    } else if (world_map.event_over) {
        game.travel.guidance = LED_BY_PAD;
        stand_on_nothing();
    }
    return false;
}
