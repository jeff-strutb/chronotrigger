/* battle_return.c: back from a battle to the map: the ways a lost or broken off battle ends, the fighters' places on
   the map, and the followers coming together again. */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"

/*
 * WHAT IT DOES: A frame of darkening the picture, a step each, while nobody moves. False when it is black.
 */
static bool darkens(void)
{
    if (field_screen.brightness == 0) {
        return false;
    }
    field_screen.brightness--;
    MapWalkAndScroll();
    FieldMoveColours();
    return true;
}

/* With the view between tiles the battle's offsets within a tile are screen offsets, not map offsets.
   On the castle stairs this can put the leader inside the wall. If the battle left the leader in place,
   keep the original footing when the reconstructed spot is closed. */
static bool keep_footing(const FieldObject *object, const BattlePlace *place, u8 column, u8 row)
{
    if (object != party_object(0) || column != object_column(object) || row != object_row(object)
        || place->dot_x != (object->screen_x & 15) || place->dot_y != (object->screen_y & 15)) {
        return false;
    }
    TileSpot tile = MapInside(column, row);
    Place before = { object->x, object->y };
    Place after = { (u16)((column * TILE_DOTS + place->dot_x) * STEP_DOT),
                    (u16)((row * TILE_DOTS + place->dot_y) * STEP_DOT) };

    return MapHeightCloses(MapGroundAtSpot(tile, after).level)
           && !MapHeightCloses(MapGroundAtSpot(tile, before).level);
}

/* Puts an object where the battle's record has it. */
static void stand_at(FieldObject *object, const BattlePlace *place)
{
    u8 column = (u8)(place->column + (MapViewLeft() >> 1)), row = (u8)(place->row + (MapViewTop() >> 1));

    if (!keep_footing(object, place, column, row)) {
        object_to_tile(object, column, row, (u8)(place->dot_x * STEP_DOT), (u8)(place->dot_y * STEP_DOT));
        object->screen_x = (s16)(place->column * TILE_DOTS + place->dot_x);
        object->screen_y = object->seen_y = (s16)(place->row * TILE_DOTS + place->dot_y);
    }
    object->pose = place->pose;
    object->pose_ticks = 0;
    ObjectRowEnter(object);
    ObjectPoseRestore(object);
}

/*
 * @routine C0:07EC FieldPlaceEnemy
 * WHAT IT DOES: Puts one enemy back on the map after a battle, or takes it off for good, as the battle has said. Its
 *   script is switched off then. When the battle ends the stay in this place, the enemies stand as the battle's last
 *   picture had them.
 */
static void place_enemy(FieldObject *object, const BattleEnemyPlace *enemy, bool place_ends)
{
    if (place_ends ? enemy->seen : enemy->remains) {
        stand_at(object, &enemy->place);
        return;
    }
    object->script_off = true;
    if (object->drawing_state < 0) {
        ObjectReleasePalette(object);
    }
    object->drawing_state = 0;
}

/*
 * @routine C0:0715 FieldPlaceFighters, C0:076B FieldPlaceEnemies, C0:0871 FieldPlaceParty, C0:08A0
 *   FieldPlacePartyMember
 * WHAT IT DOES: Puts everybody who took part in a battle on the map where the battle left them. After a lost battle
 *   the party's poses are held as they are.
 */
static void place_fighters(bool place_ends)
{
    for (unsigned n = 0; n < BATTLE_ENEMIES; n++) {
        if (battle_objects[n] != NO_OBJECT) {
            FieldObject *object = &field_objects[battle_objects[n]];

            ObjectRowLeave(object);
            place_enemy(object, &battle_request.enemies[n], place_ends);
        }
    }
    for (unsigned member = 0; member < PARTY; member++) {
        FieldObject *object = party_object(member);

        if (object == NULL) {
            continue;
        }
        ObjectRowLeave(object);
        stand_at(object, &battle_request.party[member]);
        if (game.story[STORY_BATTLE_RESULT] == BATTLE_LOST) {
            object->animation_kind = ANIMATE_STILL;
            object->fixed_pose = object->pose;
        }
    }
    SpriteListBuild();
}

/*
 * @routine C0:034B FieldGatherParty
 * WHAT IT DOES: Lets the followers come back to the leader after a battle, each by the game's own script for it.
 *   Without one the player has control at once. The battle's options can say that the party stays as it stands.
 */
void FieldGatherParty(void)
{
    if (battle_request.options & BATTLE_PARTY_STAYS_APART) {
        field_party.gathering = PARTY_IS_THERE;
        return;
    }
    if (party_object(1) == NULL) {
        field_party.player_control = true;
        field_party.gathering = PARTY_IS_THERE;
        return;
    }
    EventStartGathering(field_party.members[1]);
    field_party.gathering = PARTY_ONE_GOES;
    if (party_object(2) != NULL) {
        EventStartGathering(field_party.members[2]);
        field_party.gathering = PARTY_TWO_GO;
    }
    field_party.trail_places[1] = field_party.trail_places[2] = field_party.trail_places[0];
}

/*
 * @routine C0:0283 FieldReturnFromBattle
 * WHAT IT DOES: Goes on with the field after a battle. A lost battle is the end of the game unless the script allows
 *   it: the picture stays as the battle left it until any button is pressed, goes dark, and the game starts anew. A
 *   battle broken off sends the party back to where it entered the place, unless the script allows losing. Otherwise
 *   all go on where they fought.
 * HOW: The fighters are put on the map where the battle left them, the map's numbers and the script are as they were
 *   when the place was entered, the place's own script and the marks of the chests are done over them, and the
 *   followers gather.
 */
Flow FieldReturnFromBattle(void)
{
    enum { BACK, MAP, TREASURES, GATHER, OVER, GAME_ENDS, PLACE_ANEW };
    FlowStep *step = FLOW_ENTER_PLAIN();
    u8 result = game.story[STORY_BATTLE_RESULT];
    bool ends = result != BATTLE_WON && !(battle_request.options & BATTLE_MAY_BE_LOST);

    for (;;) {
        switch (step->at) {
        case BACK:
            place_fighters(ends);
            FieldTakeScreen();
            if (ends) {
                step->at = result == BATTLE_LOST ? OVER : PLACE_ANEW;
                break;
            }
            MapLayersLoad();
            step->at = MAP;
            return FieldStandStillFrame();
        case MAP:
            FieldMakeWindowFrame();
            WindowLoadFrameTiles();
            EventLoadScript();
            EventRunPlaceScript();
            MapTreasuresPlane();
            step->at = TREASURES;
            return FieldStandStillFrame();
        case TREASURES:
            FieldMakeLetterMap();
            WindowLoadPointerTiles();
            FieldGatherParty();
            step->at = GATHER;
            return FieldStandStillFrame();
        case OVER:
            if (((buttons.pressed | pad_pressed) & (Buttons)~BUTTONS_DIRECTIONS) == 0) {
                return FieldStandStillFrame();
            }
            step->at = GAME_ENDS;
            break;
        case GAME_ENDS:
            if (darkens()) {
                return FieldFrameEnds();
            }
            event_leave(WAY_POWER_ON, 0);
            return flow_done();
        case PLACE_ANEW:
            if (darkens()) {
                return FieldFrameEnds();
            }
            game.arrival = game.entered;
            event_leave(WAY_PLACE, 0);
            return flow_done();
        default:
            return flow_done();
        }
    }
}
