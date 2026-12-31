/*
 * event_map_change.c: event commands that take the party elsewhere: to another place or into a battle.
 *
 * A destination is four bytes of a command: a word with the place and the facing, then the column and the row.
 */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

enum { FULL_BRIGHTNESS = 15, DESTINATION_BYTES = 5 };   /* with the command's own byte */

static Arrival destination(u16 at)
{
    enum { PLACE = 0x01FF, FACING = 0x0F, FACING_MARK = 0x80 };
    u16 where = EventWord((u16)(at + 1));

    return (Arrival){
        .place = where & PLACE, .x = EventByte((u16)(at + 3)), .y = EventByte((u16)(at + 4)),
        .facing = (u8)(((where >> 9) & FACING) | ((where >> 8) & FACING_MARK))
    };
}

/*
 * @routine C0:3A83 EventBattle
 * WHAT IT DOES: Command $D8: starts a battle where the party stands, with the two bytes of settings, and waits until it
 *   is over. The player has no say until a script gives it back.
 */
EventNext EventBattle(u16 at)
{
    if (field_requests.battle) {
        return event_stop(at);
    }
    if (field_requests.battle_done) {
        field_requests.battle_done = false;
        return event_stop((u16)(at + 3));
    }
    battle_request.setup = EventByte((u16)(at + 1));
    battle_request.options = EventByte((u16)(at + 2));
    /* $D8 sets $21. The map-copy step aligns the view to a tile before battle positions are recorded. */
    field_requests.map_copy = true;
    field_requests.battle = true;
    field_party.player_control = false;
    return event_stop(at);
}

/* The main loop is asked to take the party to another place when the frame is over. The script stays at its command
   until the present place is gone. */
static EventNext ask_to_leave(u16 at, Arrival to)
{
    if (!field_requests.leave) {
        exit_taken = to;
        field_requests.leave = true;
        field_screen.brightness = FULL_BRIGHTNESS;
    }
    return event_stop(at);
}

/*
 * @routine C0:3AB7 EventGoToPlace
 * WHAT IT DOES: Command $E0: the party goes to another place.
 */
EventNext EventGoToPlace(u16 at)
{
    return ask_to_leave(at, destination(at));
}

/*
 * @routine C0:3B9E EventGoToPlaceByVariables
 * WHAT IT DOES: Command $E2: the party goes to the place that four of the script's variables describe: its number,
 *   column, row and facing.
 */
EventNext EventGoToPlaceByVariables(u16 at)
{
    return ask_to_leave(at, (Arrival){
        .place = *EventVariableAt((u16)(at + 1)), .x = (u8)*EventVariableAt((u16)(at + 2)),
        .y = (u8)*EventVariableAt((u16)(at + 3)), .facing = (u8)*EventVariableAt((u16)(at + 4))
    });
}

/*
 * @routine C0:3AF1 EventSetPlaceAfter
 * WHAT IT DOES: Command $DC: sets the place that counts as the one entered last. The party enters there again after a
 *   battle that was broken off.
 */
EventNext EventSetPlaceAfter(u16 at)
{
    game.entered = destination(at);
    return event_go_on((u16)(at + DESTINATION_BYTES));
}

/*
 * @routine C0:3B1B EventSetPlace
 * WHAT IT DOES: Command $DD: says anew which place this is and where the party came in, without going anywhere.
 */
EventNext EventSetPlace(u16 at)
{
    game.arrival = destination(at);
    return event_go_on((u16)(at + DESTINATION_BYTES));
}

/*
 * @routine C0:3B45 EventSetPlaceNoFade
 * WHAT IT DOES: Command $DE: the same, and the next place stays dark until its script brings the brightness up.
 */
EventNext EventSetPlaceNoFade(u16 at)
{
    no_fade_in = true;
    return EventSetPlace(at);
}

/*
 * @routine C0:3B4B EventGoToPlaceAtOnce
 * WHAT IT DOES: Command $E1: the party goes to another place at once.
 */
EventNext EventGoToPlaceAtOnce(u16 at)
{
    exit_taken = destination(at);
    game.left = game.arrival;
    game.arrival = exit_taken;
    event_leave(WAY_PLACE, 0);
    return event_stop(at);
}

/*
 * @routine C0:3B98 EventGoToPlaceNoFade
 * WHAT IT DOES: Command $DF: the same, and that place stays dark until its script brings the brightness up.
 */
EventNext EventGoToPlaceNoFade(u16 at)
{
    no_fade_in = true;
    return EventGoToPlaceAtOnce(at);
}

/*
 * @routine C0:3C05 EventAllowExits
 * WHAT IT DOES: Command $E3: says whether the player may leave the place, by its exits and by the menu, and lead the
 *   party.
 */
EventNext EventAllowExits(u16 at)
{
    field_party.player_control = EventByte((u16)(at + 1)) != 0;
    return event_go_on((u16)(at + 2));
}
