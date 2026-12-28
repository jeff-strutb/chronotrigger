/* A whole battle, round by round. */
#include "battle/battle.h"
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

/* How the rounds ended. */
typedef enum Ending {
    ENDING_NONE,
    ENDING_WON,
    ENDING_NO_REWARDS                   /* the party is beaten or has run, or the battle played by itself */
} Ending;

static bool is_show(void)
{
    return (battle_request.setup & SETUP_SHOW) != 0;
}

/* In a battle that plays by itself the party has the first turn, and no enemy ever gets one. */
static void set_waits_of_show(void)
{
    unsigned fighter;

    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        clocks[TIMER_TURN][fighter].left = is_member((u8)fighter) ? 1 : LONGEST_WAIT;
    }
}

/* Everything the battle begins with, and its picture. The display does not know that a battle plays by itself: the mark
   is off until it stands, and until the scripts were looked through. */
static Flow prepare_battle(void)
{
    enum { SET_UP, DISPLAY_STARTS };
    struct { u8 show; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case SET_UP:
        BattleClearMemory();
        draws_begin();
        BattleSetUp();
        k->show = battle_request.setup & SETUP_SHOW;
        battle_request.setup &= (u8)~SETUP_SHOW;
        step->at = DISPLAY_STARTS;
        // fall through
    case DISPLAY_STARTS:
        if (BattleGfxStart() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        draw_orders();
        BattleScriptPrepareAll();
        battle_request.setup |= k->show;
        if (is_show()) {
            set_waits_of_show();
        }
    }
    return flow_done();
}

/* The party is beaten: the pictures of it. */
static Flow show_defeat(void)
{
    enum { START, FALLS, LOST };
    enum { ROUNDS = 8 };
    struct { u8 rounds; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        BattleEndPartyStates();
        BattleClearEnemyMarks();
        game.story[STORY_BATTLE_RESULT] = BATTLE_LOST;
        BattleCloseAllMenus();
        defeat_shown = true;
        step->at = FALLS;
        // fall through
    case FALLS:
        for (; k->rounds < ROUNDS; k->rounds++) {
            if (BattleGfxFrame() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        }
        defeat_shown = false;
        step->at = LOST;
        // fall through
    case LOST:
        if (BattleGfxLost() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* All enemies are beaten: the pictures of it. */
static Flow show_victory(void)
{
    enum { START, POSES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleClearEnemyMarks();
        game.story[STORY_BATTLE_RESULT] = BATTLE_WON;
        BattleEndPartyStates();
        step->at = POSES;
        // fall through
    case POSES:
        if (BattleGfxWon() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* The party runs: the message and the pictures of it. For the story it is as if it had won. */
static Flow show_flight(void)
{
    enum { START, MESSAGE, PICTURES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        game.story[STORY_BATTLE_RESULT] = BATTLE_WON;
        BattleFellAllEnemies();
        step->at = MESSAGE;
        // fall through
    case MESSAGE:
        if (BattleGfxMessage(MESSAGE_FLED) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleEndPartyStates();
        BattleCloseAllMenus();
        step->at = PICTURES;
        // fall through
    case PICTURES:
        if (BattleShowMessage(TECHNIQUE_RUNS_AWAY) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleLiftTheFallen();
        BattleKeepPartyRecords();
        BattleKeepItems();
        BattleClearEnemyMarks();
    }
    return flow_done();
}

static bool enemies_left(void)
{
    unsigned fighter;

    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        if (who_stands[fighter] != WHO_NONE) {
            return true;
        }
    }
    return false;
}

/* Brings every fighter's marks up to date with his states. */
static void update_fighters(void)
{
    u8 fighter;

    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        if (is_member(fighter)) {
            BattleMarkNearDeath(fighter);
        }
        BattleMarkStates(fighter);
    }
}

/* While the gauges stand still, only the menus of members who cannot act are closed. */
static void close_menus_only(void)
{
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        if (who_takes_part[member] != WHO_NONE) {
            BattleTakeMenuFromMember(member);
        }
    }
}

/* Does what is due for each timer that found somebody. */
static Flow serve_timers(void)
{
    static Flow (*const due[TIMERS])(void) = {
        [TIMER_STOP] = BattleTimerStop, [TIMER_POISON] = BattleTimerPoison, [TIMER_SLOW] = BattleTimerSlow,
        [TIMER_HASTE] = BattleTimerHaste, [TIMER_NIMBLE] = BattleTimerNimble,
        [TIMER_SHIELD] = BattleTimerFirstBarrier, [TIMER_BLEEDS] = BattleTimerLosePoint,
        [TIMER_GAINS_MP] = BattleTimerGainMagicPoints, [TIMER_BARRIER] = BattleTimerSecondBarrier,
        [TIMER_TURN] = BattleTimerTurn,
    };
    enum { NEXT, SERVED };
    struct { u8 timer; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (; k->timer < TIMERS; k->timer++) {
        if (step->at == NEXT && !clock_was_found((Timer)k->timer)) {
            continue;
        }
        step->at = SERVED;              /* the routine itself takes the finding back, perhaps before it waits */
        if (due[k->timer]() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = NEXT;
    }
    return flow_done();
}

/* Rounds until the battle ends; a battle that plays by itself has one alone, in which everybody of the party acts. */
static Flow run_rounds(Ending *ending)
{
    enum { SHOWN, SETTLED, TIMERS_RUN, DEFEAT, VICTORY, FLIGHT };
    struct { bool odd; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case SHOWN:
            if (BattleGfxFrame() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->odd = !k->odd;
            BattleClearResults();
            step->at = SETTLED;
            // fall through
        case SETTLED:
            if (BattleUpdateWhoStands() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (party_all_down) {
                step->at = DEFEAT;
                break;
            }
            if (!enemies_left()) {
                step->at = VICTORY;
                break;
            }
            update_fighters();
            if (battle_waits) {
                close_menus_only();
            } else if (!is_show() && escape_effort != 0) {
                step->at = FLIGHT;
                break;
            } else {
                unsigned member;

                clocks_run();
                for (member = 0; member < MEMBERS; member++) {
                    gauge_wait_shown[member] = clocks[TIMER_TURN][member].left;
                }
                /* Whoever has run out is looked for and served in every other round: the pace of the battle. */
                if (k->odd) {
                    clocks_find();
                    step->at = TIMERS_RUN;
                    break;
                }
            }
            if (is_show()) {
                BattleMarkEnemiesMet();
                *ending = ENDING_NO_REWARDS;
                return flow_done();
            }
            step->at = SHOWN;
            break;

        case TIMERS_RUN:
            if (serve_timers() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (is_show()) {
                BattleMarkEnemiesMet();
                *ending = ENDING_NO_REWARDS;
                return flow_done();
            }
            step->at = SHOWN;
            break;

        case DEFEAT:
            if (show_defeat() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            *ending = ENDING_NO_REWARDS;
            return flow_done();

        case VICTORY:
            if (show_victory() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            *ending = is_show() ? ENDING_NO_REWARDS : ENDING_WON;
            return flow_done();

        case FLIGHT:
            if (show_flight() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            *ending = ENDING_NO_REWARDS;
            return flow_done();
        }
    }
}

/* What is won: money, experience, technique points, the messages about it, and the items. A battle that is to bring
   nothing still brings what the enemies have dropped. */
static Flow give_rewards(void)
{
    enum { SHARE, TOLD };
    FlowStep *step = FLOW_ENTER_PLAIN();
    unsigned i;

    switch (step->at) {
    case SHARE:
        if (battle_request.no_spoils) {
            spoils.experience = spoils.money = spoils.technique_points = 0;
        } else {
            BattleExperienceToMoney();
            BattleAddMoney(spoils.money);
            BattleShareRewards();
        }
        step->at = TOLD;
        // fall through
    case TOLD:
        if (BattleTellSpoils() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleLiftTheFallen();
        BattleKeepPartyRecords();
        BattleKeepItems();
        for (i = 0; i < SPOILS_ITEMS; i++) {
            BattleAddItem(spoils.items[i]);
        }
    }
    return flow_done();
}

/*
 * @routine C1:8006 BattleMain
 * @routine C1:8000 BattleEnter
 * WHAT IT DOES: Runs a whole battle, from the setting up to the return to the field.
 * HOW: The fighters' records and the display are set up, and the order in which the timers go through the fighters is
 * drawn. Then, a round at a time: the display's work, who still stands, the fighters' marks, and the timers. Every
 * other round each timer looks for a fighter whose clock ran out and does what is due; the last timer is the one for
 * the turns. The battle ends when the whole party is out, no enemy is left, or the party got away. A battle that was
 * won gives money, experience and items.
 */
Flow BattleMain(void)
{
    enum { PREPARE, ROUNDS, REWARDS };
    struct { Ending ending; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case PREPARE:
        if (prepare_battle() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ROUNDS;
        // fall through
    case ROUNDS:
        if (run_rounds(&k->ending) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        restore_most_points();
        step->at = REWARDS;
        // fall through
    case REWARDS:
        if (k->ending == ENDING_WON) {
            if (give_rewards() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        } else {
            BattleEndPartyStates();
            BattleLiftTheFallen();
            BattleKeepPartyRecords();
        }
        draws_end();
        BattleNoteEnemyMarks();
        BattleGfxLeave();
    }
    return flow_done();
}
