/*
 * battle_flow.h: the course of a battle, for the files of src/battle alone: its rounds, its clocks, who acts, and whom
 * he acts on. All state of the battle that is not in fighters.h is defined and emptied in battle_clearing.c.
 *
 * A round is what BattleGfxFrame shows: two frames. Each round looks who stands, lets the clocks go one step, and in
 * every other one serves what has run out. That is the battle's pace; it stays as it is however fast the machine.
 */
#ifndef CT_BATTLE_FLOW_H
#define CT_BATTLE_FLOW_H

#include "battle/fighters.h"
#include "system/flow.h"

/* ---- who is there, besides who_takes_part and who_stands ---- */

extern bool enemy_kept_back[ENEMIES];   /* $7EAF15 bit 7: he belongs to the battle, but has not come into it yet */
extern bool enemy_gone[ENEMIES];        /* $7EAE85: he fell, and it was shown */
/* Who is struck in the place of one who no longer stands: himself, until an enemy gives up his place to another. */
extern u8 fighter_stand_in[FIGHTERS];
extern bool party_all_down;

/* ---- the clocks (battle_clocks.c) ---- */

/* In the order in which they are served. */
typedef enum Timer {
    TIMER_STOP, TIMER_POISON, TIMER_SLOW, TIMER_HASTE, TIMER_NIMBLE, TIMER_SHIELD, TIMER_BLEEDS, TIMER_GAINS_MP,
    TIMER_BARRIER,
    TIMER_TURN,                         /* the wait for a fighter's next turn */
    TIMERS
} Timer;
typedef struct FighterClock {
    u8 length;                          /* the usual time: rounds of the battle */
    u8 left;
    u8 rounds;                          /* how often it runs out before its state is over */
    bool runs;                          /* set anew in each round by the fighter's states (BattleMarkStates) */
    bool ran_out;                       /* it waits to be served */
} FighterClock;
extern FighterClock clocks[TIMERS][FIGHTERS];
enum { CLOCK_ROUNDS = 10, LONGEST_WAIT = 0xFF };

/* Starts a clock from its usual time. */
void clock_start(Timer timer, u8 fighter);
/* The fighter the timer has found last, whom the routine for it is to serve. */
u8 clock_fighter(Timer timer);
void clocks_run(void);                  /* a round: one step off each clock that runs */
void clocks_find(void);                 /* every other round: each timer goes on to the next whose clock ran out */
bool clock_was_found(Timer timer);      /* the timer has found somebody who was not served yet */
void clock_is_served(Timer timer);

void BattleClearClocks(void);
void BattleSetClockLengths(void);
void BattleStartWaits(void);
void BattleNumberFighters(void);

Flow BattleTimerTurn(void);             /* battle_turns.c; the other timers' are in state_timers.c */

/* ---- the draws (battle_random.c) ---- */

/* The order in which the timers go through the fighters: drawn at the start; FIGHTER_NONE behind the last. */
extern u8 fighter_order_drawn[FIGHTERS];
/* The places 0 to 7 of the enemies who take part, in an order of their own, which a script's choice among several goes
   by (first_drawn_target); FIGHTER_NONE behind the last. */
extern u8 enemy_order_drawn[ENEMIES];
extern u8 fighters_counted;             /* the members who take part, and all eight places of enemies */

/* A number from `low` to one below `end`, 256 at most; `end` itself when it is not above `low`. In a battle that plays
   by itself it is always `low`. */
u8 BattleRandomBetween(u16 end, u8 low);
/* The same from a place of its own in the table, so that critical blows do not move the other draws on. */
u8 BattleRandomBetweenAside(u16 end, u8 low);
void draws_begin(void);                 /* where the last battle left off */
void draws_end(void);
void draw_orders(void);                 /* both */

/* ---- who acts, and on whom ---- */

typedef struct TargetList { u8 fighters[FIGHTERS]; u8 count; } TargetList;  /* FIGHTER_NONE behind the last */

extern u8 turn_actor;
extern u8 turn_kind;                    /* ActionKind: what he does */
extern u8 turn_action;                  /* its number: technique_records (a plain attack's too), item_uses,
                                           enemy_techniques, enemy_blows */
extern u8 chosen_target;                /* whom it is aimed at, from which BattleChooseActionTargets goes on */
extern TargetList turn_targets;         /* all whom it strikes */
extern TargetList chosen_targets;       /* whom a script's choice names, and then whom the display plays the action on:
                                           the first of them first */
extern bool action_failed;              /* the action cannot be done */

/* What came of a turn, for those who answer it. */
extern TargetList fighters_struck;      /* turn_targets as the turn left them */
extern u8 turn_attacker;
extern bool answers_due;                /* an enemy was struck: the enemies' scripts answer; and as long as this is set,
                                           what a script does is an answer */
extern bool party_may_answer;           /* an enemy has struck a member, whose gear may answer */

/* The last attack on each fighter, which the enemies' scripts ask for. */
typedef struct AttackNote {
    u8 attacker;                        /* 0, the first member, as long as nobody has struck him */
    u8 kind;                            /* ACTION_ATTACK, ACTION_TECHNIQUE; ACTION_NOTHING */
    u8 number;                          /* the technique; 0 of an attack */
    u8 elements;                        /* ELEMENT_BITS and SORT_ bits */
    bool special;                       /* EnemyAttack.special */
} AttackNote;
extern AttackNote last_attack_notes[FIGHTERS];
void BattleForgetWhoStruck(void);       /* turn_actor's own */

void BattleCloseMenusOfUnable(void);

/* ---- setting up (battle_setup.c, battle_clearing.c) ---- */

void BattleSetUp(void);
/* The most hit points of each member before his accessory adds to them, which he has again behind the battle. */
void keep_usual_most_points(void);
void restore_most_points(void);
void BattleClearMemory(void);           /* all state of the battle, to what it begins with, but the fighters' records */
void BattleClearCommandLists(void);     /* technique_menu */
void BattleClearShownResults(void);     /* shown_points */
void BattleClearResults(void);          /* point_changes */

/* ---- states (fighter_state_marks.c, fighters_down.c) ---- */

void BattleMarkNearDeath(u8 fighter);
extern bool confusion_seen[FIGHTERS];   /* $7EAE7A: BattleMarkStates has seen him confused the last time */
void BattleMarkStates(u8 fighter);      /* which clocks run, by the states he has now */
Flow BattleUpdateWhoStands(void);       /* and party_all_down */
void BattleClearEnemyMarks(void);       /* BattleEnemyPlace.remains, as the battle ends */
void BattleMarkEnemiesMet(void);        /* the same behind one that played by itself */
Flow BattleUpdateFighterStands(u8 fighter);
Flow BattleClearFallenEnemies(void);

#endif
