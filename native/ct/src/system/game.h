/*
 * game.h: the game that is played: what a saved game holds, and the few things the parts of the game hand to each other
 * beside it.
 *
 * `game` is written to a save as it stands (menu/save_files.c). The original's address of each field is in its comment,
 * for finding it in the record. Whoever finds a byte of the record that has no name here gives it one here.
 */
#ifndef CT_GAME_H
#define CT_GAME_H

#include "system/types.h"

typedef enum CharacterNumber { CRONO, MARLE, LUCCA, ROBO, FROG, AYLA, MAGUS, CHARACTERS, EPOCH = CHARACTERS } CharacterNumber;

enum {
    NAMES = 8,                          /* the seven and the Epoch */
    NAME_LETTERS = 6,                   /* five and an end */
    PARTY = 3, MARCHERS = 9,            /* who is active, and the whole marching order: those who wait come behind */
    BAG_PLACES = 256,
    NOBODY = 0x80,                      /* in the marching order: bit 7 */
    TECH_GROUPS = 37,                   /* sets of techniques: one a character, then the pairs and the threes */
    STORY_BYTES = 512,
    MOST_MONEY = 9999999
};

/* The figures of a character that items raise and gear changes, in the record's order. */
typedef struct Abilities { u8 power, stamina, speed, magic, accuracy, evasion, magic_defence; } Abilities;

/* A character's record, $7E2600 + 80 n. */
typedef struct Character {
    u8 number;                          /* +0 */
    u8 marks;                           /* +2 */
    u16 hp, hp_most;                    /* +3, +5 */
    u16 mp, mp_most;                    /* +7, +9 */
    Abilities abilities;                /* +11: without gear */
    u8 level;                           /* +18 */
    u32 experience;                     /* +19 */
    u32 technique_points;               /* +22: all he ever got */
    u8 kind_bits, enemy_kind, own_attack;   /* +25, +26, +27 */
    u8 states[5];                       /* +29: rows of states, bit 7 of the first: fallen */
    u8 guards[3];                       /* +34: states he cannot get, by rows */
    u8 gear_states[2];                  /* +37: what gear gives for good */
    u8 helmet, armour, weapon, accessory;   /* +39 to +42: items */
    u16 experience_wanted;              /* +43: still, for the next level */
    u16 points_wanted;                  /* +45: still, for the next technique */
    Abilities raised;                   /* +47: each as it is at level 1, what items gave for good added */
    Abilities with_gear;                /* +54 */
    u8 attack, defence;                 /* +61, +62 */
    u16 hp_most_with_gear;              /* +63 */
} Character;

/* The settings, $7E2990 to $7E299A. */
typedef struct Settings {
    u8 battle_speed;                    /* $2990 bits 0 to 2 */
    bool mono;                          /* bit 3 */
    bool own_buttons;                   /* bit 4 */
    bool menu_cursor_kept;              /* bit 5 */
    bool active_mode;                   /* bit 6: else the enemies wait while the player chooses */
    bool help_window;                   /* bit 7: a line says what a technique does */
    u8 window_design;                   /* $2991 bits 0 to 2 */
    u8 message_speed;                   /* bits 3 to 5 */
    bool command_cursor_kept;           /* bit 6 */
    bool list_cursors_kept;             /* bit 7 */
    u8 gauge_form;                      /* $2992 bits 0 and 1 */
    u8 buttons[8];                      /* $2993: which button does each of the eight actions */
    u8 own_layout[8];                   /* $0408: the layout that the player has made, which `buttons` has while own_buttons
                                           is set */
} Settings;

/* The playing time ($7E0400): frames and seconds as numbers, from there on digit by digit. */
typedef struct PlayTime {
    u8 frames, seconds;                 /* up to 59 */
    u8 minute_ones, minute_tens, hour_ones, hour_tens;
    bool past_hundred_hours;            /* $0406 */
} PlayTime;

/* A place that is entered or was left: its number and where in it ($7E0100). Numbers from FIRST_WORLD up are the world
   maps. */
enum { FIRST_WORLD = 0x1F0, WORLDS_END = 0x1FF };
typedef struct Arrival {
    u16 place;
    u8 x, y;                            /* map tiles */
    u8 facing;                          /* bits 0 and 1 the way; 2 and 3 the depth of the leader's sprites; and on */
} Arrival;

typedef struct Spot { u16 x, y; } Spot; /* on a world map, in pixels */

/* How the party travels over the worlds ($7E027E to $7E02B0). */
typedef struct WorldTravel {
    u8 by, by_before;                   /* $027E: who has the pad: 0 on foot, 2 the Epoch, 3 the Dactyls, 4 getting on, 5 off */
    u8 guidance, guidance_before;       /* $0280: 0 the pad leads, 1 a script */
    u8 place_signs;                     /* $0282 */
    Spot walkers[PARTY];                /* $0283 */
    u8 craft;                           /* $028F */
    Spot epoch;                         /* $0290 */
    u8 epoch_status;                    /* $0294 */
    Spot other_craft;                   /* $0295 */
    u8 other_craft_status;              /* $0299: bit 6, as in the two beside it: the game cannot be saved there */
    Spot dactyl;                        /* $029A */
    u8 dactyl_status;                   /* $029E */
    u16 world_of_epoch;                 /* $029F */
    Spot air_place;                     /* $02A2 */
    Spot wings[PARTY - 1];              /* $02A6 */
    u8 song;                            /* $02AE */
    u16 chosen_time;                    /* $02AF */
} WorldTravel;

/* Where the hands of a battle were left, for each character, and in the item list ($7E2C7C). */
typedef struct KeptCursors { u8 of_character[CHARACTERS][4]; u8 item_top, item_row; } KeptCursors;

typedef struct Game {
    u8 bag_items[BAG_PLACES];           /* $7E2400: 0 for an empty place */
    u8 bag_counts[BAG_PLACES];          /* $7E2500 */
    Character characters[CHARACTERS];   /* $7E2600 */
    u8 techniques_counted[CHARACTERS];  /* $7E2830 */
    u8 techniques[TECH_GROUPS];         /* $7E2837: bit 7 the first of a set */
    u8 accessories_worn[5];             /* $7E2857: bit 7: somebody wears that one of the special ones */
    u8 march[MARCHERS];                 /* $7E2980: leader, second, third, then those who wait; NOBODY */
    Settings settings;                  /* $7E2990 */
    u16 times_saved;                    /* $7E299C */
    u8 rounds_finished;                 /* $7E299E: how often this game was played to its end */
    bool begun;                         /* $7E299F: the first name of a new game is entered */
    u8 number_begun;                    /* $7E29AD: the frame count when it began; and where battles read on in the table of
                                           random numbers */
    u8 song;                            /* $7E29AE: that plays */
    u8 joined;                          /* $7E29AF: a bit for each character, bit 7 the first */
    u8 names[NAMES][NAME_LETTERS];      /* $7E2C23: in the glyphs of the language the names are in */
    u32 money;                          /* $7E2C53 */
    KeptCursors kept_cursors;           /* $7E2C7C */
    PlayTime time;                      /* $7E0400 */
    Arrival arrival;                    /* $7E0100: where the party is, or comes to */
    Arrival left;                       /* $7E0105: where it goes back to */
    Arrival entered;                    /* $7E010A: the place as it was entered the last time */
    WorldTravel travel;                 /* $7E027E */
    u8 story[STORY_BYTES];              /* $7F0000: what has happened so far. [0] is how far the story has come; the others
                                           are bits, and numbers that scripts keep */

    /* Not the original's. */
    _Alignas(u32) bool names_japanese;  /* which language's glyphs `names` has */
    u8 other_names[NAMES][NAME_LETTERS];    /* theirs in the other one; all 0: none yet */
} Game;
extern Game game;

/* The bytes of game.story that parts other than the event scripts know. Each part adds those it needs. */
enum StoryByte {
    STORY_PROGRESS = 0x000,
    STORY_CHESTS = 0x001,               /* 63 bytes: a bit for each chest that is empty */
    STORY_TITLE_LEFT = 0x060,           /* a button ended the title, and neither L nor R was held with it */
    STORY_GAME = 0x061,                 /* 0 no game yet, 1 a new one begun, 2 there are saved games */
    STORY_FIGHTER_MARKS = 0x0B4,        /* 7: a byte for each character that the field can give to its fighter */
    STORY_FIGHTER_FLAGS = 0x0BA,        /* bit 0 the fighters get those bytes and the party's things are taken away; 1 escape is
                                           allowed, the bag is shown anyway */
    STORY_EPOCH_ARRIVAL = 0x0CC,
    STORY_EPOCH_SCENE = 0x0CD,          /* how far the scene of its arrival has come */
    STORY_SHOP_PRICES = 0x1CD,          /* 2: what a shop's prices are multiplied by, in 256ths */
    STORY_PLACE_MARKS = 0x1CE,          /* 2, over the last: bit 15: resting is allowed here */
    STORY_SONG_FLAGS = 0x1CF,
    STORY_MEMBERS_WHO_STAY = 0x1DF,
    STORY_MAGIC_TAUGHT = 0x1E0,         /* a bit for each character, bit 0 the first */
    STORY_BATTLE_RESULT = 0x1EC,
    STORY_BATTLE_SONG_OFF = 0x1ED,
    STORY_ENEMIES_FALLEN = 0x1EE,
    STORY_WORLD_CLOSED = 0x1F4,
    STORY_WORLD_SONG = 0x1F5
};
static inline u16 story_word(unsigned at) { return (u16)(game.story[at] | game.story[at + 1] << 8); }
static inline void story_word_set(unsigned at, u16 value)
{
    game.story[at] = (u8)value;
    game.story[at + 1] = (u8)(value >> 8);
}

/* ---- what one part of the game hands to another ---- */

extern bool play_time_stopped;          /* $7E0407 */
void play_time_goes_on(void);           /* a frame more, in the frame work of whoever has the screen (menu/frame_interrupt.c) */
extern u8 last_saved_place;             /* $7E0414: which saved game was last saved or loaded, 0 to 2; NO_SAVED_PLACE */
enum { SAVED_PLACES = 3, NO_SAVED_PLACE = 0xFF };

/* A battle asked for, and what the field tells of the place and of those on it ($7E2980 to $7E2C7B). The battle is fought on
   the field's own picture, which field/field_video.h has with all there is to say of it. As it ends, the battle writes the
   places and poses of everybody back into `party` and `enemies` (BattleGfxClose), beaten or not, and how it ended into
   game.story[STORY_BATTLE_RESULT]; the field puts them on the map there (field/battle_return.c). Whether an enemy is taken off
   the map is for the field to say, by what it wrote itself; the battle leaves everything else in here alone. */
typedef struct BattlePlace {
    u8 column, row, dot_x, dot_y;       /* on the screen: map tiles of 16 dots, and dots in the tile */
    u8 pose;                            /* of the figure's poses (data/field_figures_tables.h) */
} BattlePlace;
enum { BATTLE_ENEMIES = 8 };
/* An enemy, in the place of the battle's that its script gave it when the place was entered. */
typedef struct BattleEnemyPlace {
    BattlePlace place;
    bool there;                         /* +5 and +6: else 0xFFFF in the record */
    u8 kind;                            /* +5: the enemy; enemy_looks (data/field_figures_tables.h) has it too */
    u8 flags;                           /* +6: always 0 */
    u8 size;                            /* +7 bits 0 and 1: LookSize (data/field_figures_tables.h) */
    bool stays;                         /* +7 bit 6: an enemy of the field's second kind: beaten, it is not dissolved */
    bool kept_back;                     /* +7 bit 7: hidden as the battle begins */
    u8 palette;                         /* +8: line of sprite colours, 1 to 3 in screen_colours */
    u8 picture_set;                     /* +9: whose tiles it is drawn with: a figure (figure_tiles) */
    u16 colours;                        /* its own row of figure_colours, whoever has the palette */
    bool seen;                          /* the battle's answer: it was in the picture as the battle ended */
    bool remains;                       /* and it stands on the map again behind the battle (what is left of +7) */
} BattleEnemyPlace;
typedef enum BattleOption {             /* $7E2A1F */
    BATTLE_PARTY_STAYS_APART = 0x80,    /* the followers do not come back to the leader after it */
    BATTLE_MUSIC_PLAYS_ON = 0x40,       /* the place's song goes on through it */
    BATTLE_MAY_BE_LOST = 0x20           /* a lost battle is not the end of the game */
} BattleOption;
typedef enum BattleResult { BATTLE_WON = 0, BATTLE_LOST = 1, BATTLE_BROKEN_OFF = 2 } BattleResult;
typedef struct BattleRequest {
    u8 setup;                           /* $7E2989: bit 2 leaves the squares of the party free, 4 its sprites lie before all */
    u8 options;                         /* $7E2A1F: BattleOption, and on */
    u8 scene_marks;                     /* $7E2A21 */
    u8 fixed_orders;                    /* $7E29AC */
    bool no_spoils;                     /* $7E2880 */
    BattlePlace party[PARTY];           /* $7E29B0 */
    BattleEnemyPlace enemies[BATTLE_ENEMIES];   /* $7E29BF */
    u8 walls[2][16][16];                /* $7E2A23: of the two layers, by row and column; bit 7: cannot be used */
} BattleRequest;
extern BattleRequest battle_request;

/* The colours of the picture, by 16 for each palette, 128 up the sprites' ($7E2000, $7E2200): as they should be, and as
   fades and flashes have changed them, which is what is seen. The field, the battle's display and the scenes work on the same.
   Whoever has the screen copies shown_colours into picture.colours in its frame work. */
extern u16 screen_colours[256];
extern u16 shown_colours[256];

/* The scenes (scene/scene.h): which is asked for, and what it hands back. */
typedef struct SceneRequest {
    u16 number;                         /* $7E0384, and flags for how */
    bool without_sound;                 /* $7E0388 */
    u8 music;                           /* $7E038A: to go on with after it */
} SceneRequest;
extern SceneRequest scene_request;

static inline Character *member_of(unsigned place) { return &game.characters[game.march[place] & 7]; }
static inline bool member_there(unsigned place) { return (game.march[place] & NOBODY) == 0; }

#endif
