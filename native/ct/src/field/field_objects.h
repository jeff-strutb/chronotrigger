/*
 * field_objects.h: everybody and everything that can move, be talked to or run a script in a place: field_objects, one
 * after the other as the place's script has them. Object 0 is the place itself; it has a script and nothing to show.
 *
 * An object is known by its number, 0 to 63. NO_OBJECT is nobody. The event scripts' own bytes have the number twice
 * (EventObjectAt, field_events.h).
 *
 * How a frame of the objects goes (FieldRunObjects, main_loop.c):
 *
 *   EventQueueObjects, EventRunQueue    their scripts have their turns; a command sets a step, an animation, a pose
 *   ObjectsMoveAndShow                  each goes its step; who comes onto the screen is taken in and who leaves let go
 *   ObjectPosesRun                      whose animation has gone on gets its next pose, tiles and sprites
 *   SpriteListBuild                     field_sprites, from the lowest row of the screen up
 *
 * What the original spread over several frames for want of time (pictures made in parts and sent in turns, scripts left
 * for the next frame) is done at once here: a pose is seen in the frame it is set in.
 *
 * Nobody shares. Each object has room in field_sprite_tiles for the largest picture there is and a palette of its own,
 * for as long as the place lasts: nothing is searched for, taken, given back or refused, and nobody is left out.
 *
 * On the screen. `on_screen` is the original's: near its own screen of 256 by 224 dots, by which scripts, talk, walls and
 * battles go. In a wide picture more people are seen: `in_picture` says so, and only drawing asks for it. Both kinds have
 * their pose and their colours.
 */
#ifndef CT_FIELD_OBJECTS_H
#define CT_FIELD_OBJECTS_H

#include "data/field_figures_tables.h"
#include "field/field_map.h"

enum {
    FIELD_OBJECTS = 64,
    NO_OBJECT = 0xFF,
    NO_POSE = 0xFF,
    NO_ROW = -0x4000,
    EVENT_LEVELS = 8                    /* of a script's functions: 0 the most urgent, 7 nothing runs */
};

/* $7E1100. The first three are the party's places. */
typedef enum ObjectType {
    OBJECT_LEADER, OBJECT_SECOND, OBJECT_THIRD,
    OBJECT_APART,                       /* one of the seven who acts apart from the party */
    OBJECT_PERSON,
    OBJECT_ENEMY,
    OBJECT_ENEMY_STAYS,                 /* an enemy that is not dissolved when it is beaten */
    OBJECT_BARE,                        /* nobody: a script, or a spot that can be touched */
    OBJECT_FREE                         /* moves by its script alone: never shown nor moved by the objects' frame */
} ObjectType;

typedef enum Facing { FACE_UP, FACE_DOWN, FACE_LEFT, FACE_RIGHT, FACINGS } Facing;

typedef enum AnimationKind {
    ANIMATE_BY_MOVEMENT,                /* standing, walking, running */
    ANIMATE_LOOP,                       /* `animation`, set by a script */
    ANIMATE_COUNTED,                    /* `counted_animation`, animation_turns times; then its last pose stays */
    ANIMATE_STILL                       /* fixed_pose */
} AnimationKind;
/* Numbers of animations that everybody has or the party's seven have. */
enum { ANIMATION_STAND = 0, ANIMATION_WALK = 1, ANIMATION_RUN = 6, ANIMATION_RUN_HELD = 0x17, ANIMATION_CHOOSES = 0x19,
       ANIMATION_CLIMB = 0x1B, ANIMATION_IDLE = 0x21 };

/* How an object is drawn between the map's layers and the others, $7E0F80. */
typedef enum DepthList { DEPTH_ORDINARY, DEPTH_BEHIND, DEPTH_BEFORE } DepthList;

typedef struct FieldObject {
    /* ---- who it is ---- */
    u8 type;                            /* ObjectType */
    bool out_of_play;                   /* bit 7 of the type: gone, or a character who is not with the party */
    u8 kind;                            /* the character, person or enemy: $7E1101 */
    FigureLook look;                    /* its figure, poses, animations, colours and size; $7E1200 to $7E15FF */
    u16 colours;                        /* row of figure_colours; a script can give it another than the look's */

    /* ---- where, and how it moves ---- */
    u16 x, y;                           /* on the map, places (field_map.h); high bytes the tile: $7E1800, $7E1880.
                                           NO_PLACE_YET */
    s16 step_x, step_y;                 /* $7E1900, $7E1980 */
    u8 speed;                           /* $7E1A00: 16ths of a dot a frame */
    u8 steps_left;                      /* $7E1A01: frames it still goes on; bit 7 has no meaning of its own */
    bool jumps;                         /* $7E1B80: needs no free tile, and `fall` is added to step_y each frame */
    u8 fall;                            /* $7E1B81 */
    u8 walk_state;                      /* $7F0B00: 0 it stays in its tile, 1 to 127 it may cross one edge, 128 up any;
                                           and how far a walk to somewhere is */
    bool keeps_off_closed;              /* $7E1C80 bit 0: it does not go where the ground is closed to it */
    bool stops_for_objects;             /* bit 1: nor through others */
    bool arrives_mid_tile;              /* $7E1C81 bit 0: a walk ends exactly in the tile's middle */
    bool arrives_exactly;               /* bit 1: and one to an object exactly at its place */
    bool solid;                         /* $7E1B01 bit 0: in others' way */
    bool can_be_pushed;                 /* bit 1 */

    /* ---- how it looks ---- */
    s8 drawing_state;                   /* $7E1A81: above 0 it is drawn; 0 it is not; below 0 it is kept back, an enemy
                                           that a battle brings out */
    u8 facing;                          /* Facing: $7E1600 */
    u8 animation, animation_kind;       /* $7E1680, $7E1780 AnimationKind */
    u8 counted_animation, animation_turns;      /* $7E1781, $7F0B01: 0 not begun, 1 done, else times and one more,
                                                   which goes down by 2 at a step's end and by 1 where a pose list ends */
    u8 animation_step;                  /* $7E1681; ANIMATION_RESTARTS: the next tick makes it 0 */
    u8 pose_ticks;                      /* $7E1601: frames the pose still stands */
    u8 fixed_pose, pose;                /* $7E1301, $7E0F01 */
    u8 upper_priority, lower_priority;  /* $7E0C00: sprite priority of its upper part and its lower, 2 or 3 */
    bool depth_by_ground;               /* $7E0F80 bit 7: the two follow the tile it stands on; else a script has set
                                           them */
    u8 depth_list;                      /* DepthList */
    u8 palette_number;                  /* $7E0F81: 0 to 7, the one of the original's eight palettes it had: by that
                                           number scripts and colour effects mean it. NO_PALETTE_NUMBER: no script can,
                                           but the place's colour effects reach it by the one it would have
                                           (sprite_palettes.c) */
    s8 colour_effect;                   /* $7F0B80: the one of moving_colours it has begun; NO_COLOUR_EFFECT */

    bool on_screen, in_picture;         /* $7E0F00 */
    s16 screen_x, screen_y;             /* $7E0A00, $7E0A80: of the spot it stands on, on the original's screen */
    s16 seen_y;                         /* its line there when it was last shown; the dialogue window keeps away from it */
    s16 row;                            /* its row in the drawing order, of four lines each, or NO_ROW */
    u8 before, after;                   /* its neighbours in that row's list, or NO_OBJECT */

    bool has_sprites;                   /* $7E1B00 bit 7: object_sprites and its tiles show its pose */
    bool pose_waits;                    /* its animation has gone on: ObjectPosesRun makes the pose (the original's
                                           queue) */
    u8 battle_place;                    /* an enemy's place in battles, 0 to 7 (from $7E0D00); NO_OBJECT: none */

    /* ---- its script (event_run.c) ---- */
    u16 script_at;                      /* $7E1180: where it goes on */
    u16 saved_at[EVENT_LEVELS];         /* $7F0580: where it goes on at each level; 0: nothing is saved */
    u8 level;                           /* $7E1C00 */
    u8 script_delay, script_countdown;  /* $7E1000: frames from turn to turn */
    bool script_off;                    /* bit 7 of the delay */
    bool in_queue;                      /* $7E1080 */
    bool functions_off;                 /* $7E1C01: it can be neither talked to nor called */
    bool command_under_way;             /* $7E1A80: a movement command has begun and goes on */
    bool awaits_call;                   /* $7F0980 */
    bool text_shown;                    /* $7F0A00: a text of its was asked for and has not been read to its end */
    u8 wait_turns;                      /* $7F0A01 */
    u16 result;                         /* $7F0A80: the answer or value its script last fetched */
} FieldObject;

enum { ANIMATION_RESTARTS = 0xFF, NO_COLOUR_EFFECT = -1, NO_PALETTE_NUMBER = 0xFF, NO_PLACE_YET = 0xFF00 };

extern FieldObject field_objects[FIELD_OBJECTS];
extern u8 object_count;                 /* $7F2000 */
extern u8 current_object;               /* $7E016D: whose script runs; the objects' own frame hands its object as an
                                           argument */
#define OBJECT_NOW (&field_objects[current_object])

static inline u8 object_column(const FieldObject *object) { return (u8)(object->x >> 8); }
static inline u8 object_row(const FieldObject *object) { return (u8)(object->y >> 8); }
static inline void object_to_tile(FieldObject *object, u8 column, u8 row, u8 in_x, u8 in_y)
{
    object->x = (u16)(column << 8 | in_x);
    object->y = (u16)(row << 8 | in_y);
}
static inline bool object_is_party(const FieldObject *object)
{
    return object->type <= OBJECT_THIRD && !object->out_of_play;
}
static inline bool object_is_enemy(const FieldObject *object)
{
    return (object->type == OBJECT_ENEMY || object->type == OBJECT_ENEMY_STAYS) && !object->out_of_play;
}

/* ---- the party on the map ---- */

enum { TRAIL_STEPS = 128 };
/* A step the leader has made, which the followers make after it: $7F0C00 to $7F0FFF. */
typedef struct TrailStep {
    s8 step_x, step_y;                  /* what the leader went */
    s8 pad_x, pad_y;                    /* and what the pad asked for */
    u8 upper_priority, lower_priority;
    bool on_ladder, is_pushed;
} TrailStep;

typedef struct FieldParty {
    u8 members[PARTY];                  /* $7E0197: the objects of leader, second, third; NO_OBJECT */
    u8 characters[CHARACTERS];          /* $7E018D: of each of the seven; NO_OBJECT: not in this place */
    u8 known[PARTY];                    /* $7E0194: game.march as the field has set it up */
    u8 talk;                            /* $7E01EB: the object the leader stands before and can act on, or NO_OBJECT */
    u8 large_object;                    /* $7E01AE: the one of 24 sprites, or NO_OBJECT */
    u8 placed;                          /* $7E0178: 1 somebody has joined and is to be put behind the leader, 2 is
                                           there */
    u8 sending;                         /* $7F03FC: PartyGoing: a script has sent the party to tiles of their own */
    u8 gathering;                       /* $7F03FE: PartyGoing: the followers come to the leader */
    bool gather_command;                /* $7E0154 bit 0: a script waits for that */
    bool push_under_way;                /* $7E0154 bit 1: something is being pushed, and nothing else can be */
    bool player_control;                /* $7E011F */
    u16 still_frames;                   /* $7E0158: since the leader moved last, up to 1023, then round from 512 */
    bool long_still;                    /* bit 15: it has been round */

    TrailStep trail[TRAIL_STEPS];
    u8 trail_places[PARTY];             /* $7E01AB: the leader's newest step, and how far the others have come */
} FieldParty;
extern FieldParty field_party;
/* sending and gathering: 0 nothing; begun with 3 less the members on their way and one more: each arrival counts it
   up. */
typedef enum PartyGoing {
    PARTY_STAYS = 0, PARTY_TWO_GO = 1, PARTY_ONE_GOES = 2, PARTY_IS_THERE = 3, PARTY_ALL_STARTED = 4
} PartyGoing;

static inline FieldObject *party_object(unsigned member)
{
    return field_party.members[member] == NO_OBJECT ? NULL : &field_objects[field_party.members[member]];
}

/* ---- the drawing order: a list of objects for each four lines of the map ----
 *
 * A signed map position has sixteen places per dot. Each row covers 64 places, including those above zero. */

enum { OBJECT_ROW_FIRST = -512, OBJECT_ROW_END = 1024 };
extern u8 row_first[OBJECT_ROW_END - OBJECT_ROW_FIRST];         /* $7E0E00: each list's head, or NO_OBJECT */

/* ---- what an object's sprites are made of (object_poses.c) ---- */

/* The list of sprites is shown a frame after it is made, when the next poses are made already. So an object has two rooms
   for tiles: a pose goes into the one that the list last made does not show, and the picture never has the tiles of one
   pose at the places of another. */
typedef struct ObjectRoom {
    u8 made;                            /* the room that object_sprites is for */
    u8 listed;                          /* the one that is in field_sprites */
} ObjectRoom;
extern ObjectRoom object_rooms[FIELD_OBJECTS];

/* Room for LOOK_SPRITES_MOST sprites of 16 by 16: sprite n's first tile, with the next one and the two that are 16
   further on. In front of all of them are the 512 of the small sprites and effects, by the original's numbers. */
static inline u16 object_tile(unsigned object, unsigned sprite)
{
    return (u16)(FIELD_FIGURE_TILES + (object * FIGURE_ROOMS + object_rooms[object].made) * FIELD_FIGURE_ROOM
                 + sprite / 8 * 32 + sprite % 8 * 2);
}

/* An object's sprites hang on the spot it stands on: `dx` and `dy` from there. */
typedef struct ObjectSprite {
    s8 dx, dy;
    bool upper;                         /* it takes the object's upper_priority, else the lower one */
} ObjectSprite;
extern ObjectSprite object_sprites[FIELD_OBJECTS][LOOK_SPRITES_MOST];   /* look_sprites(look.size) of them */

/* ---- object_shown.c ---- */

void ObjectsMoveAndShow(void);          /* the objects' frame */
void ObjectsShowAtStart(void);          /* before a map's first picture */
void ObjectStatesClear(void);           /* nobody is on the screen */
void ObjectSpritesClear(void);          /* nobody has sprites any more */
void ObjectLetGo(u8 object);            /* it is on the screen no more: palette number, row, and the window of who
                                           speaks */

/* ---- object_move.c, object_heading.c, object_ahead.c ---- */

void ObjectMove(FieldObject *object);   /* a step of its walk; ObjectMoveMember is one with it */
void ObjectScreenPlace(FieldObject *object);    /* screen_x and screen_y, by the view */

/* 256 to a full turn: 0 right, 0x40 down, 0x80 left, 0xC0 up. */
u8 ObjectDirectionTo(TileSpot from, TileSpot to);
void ObjectStepByDirection(FieldObject *object, u8 direction);  /* step_x and step_y, by its speed */
void ObjectStepOnGround(FieldObject *object, u8 direction);     /* the same where the ground is open to it, and its
                                                                   priorities */
u8 FieldRandom(void);                   /* the next of random_numbers: $7E01F8, field_random_index */
extern u8 field_random_index;

bool ObjectReachedLowerEdge(const FieldObject *object);         /* of the scrolling's limits */
bool ObjectReachedUpperEdge(const FieldObject *object);
bool ObjectReachedRightEdge(const FieldObject *object);
bool ObjectReachedLeftEdge(const FieldObject *object);
bool ObjectFindBlocker(const FieldObject *object);              /* a solid one stands within a tile ahead of it */

/* ---- event_object_animation.c ---- */

void ObjectAnimateWalk(FieldObject *object);    /* standing, walking or running, by its movement */
void ObjectAnimateStand(FieldObject *object);

/* ---- object_poses_run.c, object_poses.c ---- */

void ObjectAnimationTick(FieldObject *object);  /* a frame of its animation; sets pose_waits when it goes a step on */
void ObjectPosesRun(void);              /* the poses of all who wait for one */
void ObjectPoseMake(FieldObject *object);       /* pose, tiles and sprites as its animation stands now */
void ObjectPoseRestore(FieldObject *object);    /* those of the pose it has (`pose`), as after a battle */
u8 ObjectPoseLookUp(FieldObject *object);       /* the pose by its animation, or NO_POSE: it stays */

/* ---- object_rows.c, sprite_list.c, object_sprite_place.c ---- */

void ObjectListsClear(void);
void ObjectRowEnter(FieldObject *object);       /* at the head of its row's list */
void ObjectRowLeave(FieldObject *object);
void SpriteListBuild(void);             /* field_sprites (field_video.h) */

/* ---- sprite_palettes.c ---- */

void MapLoadColours(void);              /* the place's, into screen_colours */
void MapLoadWindowColours(void);        /* the window's design; and all of them into shown_colours */
/* An object's colours are its own at once and stay so. What is taken and given back is a palette number: by it scripts
   mean the object, and a battle finds the enemies' colours in screen_colours. The rules are the original's. */
void ObjectPalettesFree(void);          /* nobody has a number */
void ObjectTakePalette(FieldObject *object);            /* its colours, and a number by its type */
void ObjectFindEnemyPalette(FieldObject *object);       /* one of 1 to 3, for a battle */
void ObjectReleasePalette(FieldObject *object);
void ObjectLoadColours(FieldObject *object);            /* its row of figure_colours, as nothing had changed them: its own
                                                           palette, and the one of its number */
extern bool palette_numbers_stay;       /* $7E0154 bit 7: a script has given them; nobody takes or gives back one */

/* ---- party_follow.c, party_pictures.c ---- */

void PartyTrailStart(void);             /* on a new map, by the ground where the party comes in */
void PartyTrailRestart(void);           /* the followers are where the leader is */
void PartyLeaderStep(void);
void PartyFollowerStep(unsigned member);        /* PartySecondStep, PartyThirdStep: 1 or 2 */
/* Facing and picture by two speeds, asked for by the pad: none, a dot a frame or two each way. `pushed`: on ground that
   moves, where a member who runs shows the running picture though it gets nowhere. */
void PartyMoveBySpeeds(FieldObject *member, s8 across, s8 down, bool pushed);
void PartyPictureClimb(FieldObject *member);

#endif
