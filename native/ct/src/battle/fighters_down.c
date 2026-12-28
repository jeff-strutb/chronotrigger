/* fighters_down.c: who still stands, who has just fallen, and what is shown of it. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

/*
 * @routine C1:B223 BattleUpdateWhoStands
 * WHAT IT DOES: Goes through all fighters, takes out those who are down, and sees whether the whole party is.
 * HOW: An enemy who is out himself, and whose aim is too, has to look for a new action when he comes (back).
 */
Flow BattleUpdateWhoStands(void)
{
    struct { u8 fighter; } *k;
    FlowStep *step = FLOW_ENTER(k);
    unsigned member;

    (void)step;
    for (; k->fighter < FIGHTERS; k->fighter++) {
        if (BattleUpdateFighterStands(k->fighter) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (is_enemy(k->fighter) && who_stands[k->fighter] == WHO_NONE) {
            unsigned enemy = k->fighter - FIRST_ENEMY;
            u8 aim = enemy_aims[enemy];

            if (aim < FIGHTERS && who_stands[aim] == WHO_NONE) {
                enemy_turns[enemy].part_begun = PART_NONE;
                enemy_turns[enemy].ready = false;
            }
        }
    }
    party_all_down = true;
    for (member = 0; member < MEMBERS; member++) {
        if (who_stands[member] != WHO_NONE) {
            party_all_down = false;
        }
    }
    return flow_done();
}

/* Takes one who is down, or who is kept back, out of the battle: his states and his clocks end. */
static void take_out(u8 fighter)
{
    Fighter *who = &fighters[fighter];
    unsigned row, timer;

    who_stands[fighter] = WHO_NONE;
    for (row = ROW_AILMENTS; row < STATE_ROWS; row++) {
        who->states[row] = 0;
    }
    who->marks &= (u8)~MARK_NEAR_DEATH;
    for (timer = 0; timer < TIMERS; timer++) {
        clocks[timer][fighter].runs = clocks[timer][fighter].ran_out = false;
    }
}

/* A member comes back by himself, with five times his magic in hit points: what is to be shown of it. */
static void begin_to_come_back(u8 member)
{
    enum { TIMES_MAGIC = 5 };
    unsigned points = TIMES_MAGIC * fighters[member].now.magic;

    BattleShowPoints(0, member, points, POINTS_HP_GAIN);
    BattleEnterResult(0, member, -(s32)points, false);
    battle_action = (BattleAction){
        .actor = 0, .kind = ACTION_TECHNIQUE, .number = TECHNIQUE_COMES_BACK,
        .partners = { FIGHTER_NONE, FIGHTER_NONE },
    };
    chosen_targets = target_alone(member);
    BattleOrderMainTarget();
}

static void stand_up(u8 fighter)
{
    fighters[fighter].states[ROW_FALLEN] &= (u8)~STATE_FALLEN;
    who_stands[fighter] = who_takes_part[fighter];
    clocks[TIMER_TURN][fighter].runs = true;
}

/*
 * @routine C1:B279 BattleUpdateFighterStands
 * WHAT IT DOES: Settles whether one fighter stands, and clears away one who has no hit points left.
 * HOW: A fallen member's wait begins anew; but one who wears what brings him back comes back at once, for that once. An
 * enemy is marked for his fall to be shown, unless that was done or he has not come into the battle yet.
 */
Flow BattleUpdateFighterStands(u8 fighter)
{
    enum { LOOK, COMES_BACK, TOLD };
    FlowStep *step = FLOW_ENTER_PLAIN();
    Fighter *who = &fighters[fighter];

    switch (step->at) {
    case LOOK: {
        bool kept_back = is_enemy(fighter) && enemy_kept_back[fighter - FIRST_ENEMY];

        if (who_takes_part[fighter] == WHO_NONE) {
            return flow_done();
        }
        stand_up(fighter);
        if (!kept_back) {
            if (who->hp != 0) {
                return flow_done();
            }
            who->states[ROW_FALLEN] = STATE_FALLEN;
        }
        take_out(fighter);
        if (is_enemy(fighter)) {
            unsigned enemy = fighter - FIRST_ENEMY;

            if (!kept_back && !enemy_gone[enemy]) {
                enemy_falls[enemy] = true;
                any_enemy_falls = true;
            }
            return flow_done();
        }
        if (!(who->guards[ROW_FALLEN] & GUARD_COMES_BACK)) {
            FighterClock *wait = &clocks[TIMER_TURN][fighter];

            wait->left = gauge_wait_shown[fighter] = gauge_length_shown[fighter] = wait->length;
            return flow_done();
        }
        who->guards[ROW_FALLEN] &= (u8)~GUARD_COMES_BACK;
        begin_to_come_back(fighter);
        step->at = COMES_BACK;
    }
        // fall through
    case COMES_BACK:
        if (BattleShowActionAndSettle() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        message_values.numbers[0] = who_takes_part[fighter];
        step->at = TOLD;
        // fall through
    case TOLD:
        if (BattleGfxMessage(MESSAGE_CAME_BACK) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleClearShownResults();
        if (who->hp != 0) {
            stand_up(fighter);
        }
    }
    return flow_done();
}

/*
 * @routine C1:B3BB BattleClearEnemyMarks
 * WHAT IT DOES: The end of a battle that was won, lost or fled from: only the enemies of the field's second kind, that
 * stay lying there, are to be on the map again, whatever their size and whether they were seen or not.
 */
void BattleClearEnemyMarks(void)
{
    for (unsigned enemy = 0; enemy < ENEMIES; enemy++) {
        battle_request.enemies[enemy].remains = battle_request.enemies[enemy].stays;
    }
}

/*
 * @routine C1:B3D2 BattleMarkEnemiesMet
 * WHAT IT DOES: The end of a battle that played by itself: all who took part in it are on the map again. One who did
 * not come into it is as the field had him.
 */
void BattleMarkEnemiesMet(void)
{
    for (unsigned enemy = 0; enemy < ENEMIES; enemy++) {
        BattleEnemyPlace *place = &battle_request.enemies[enemy];
        bool met = who_takes_part[FIRST_ENEMY + enemy] != WHO_NONE && !enemy_kept_back[enemy];

        place->remains = met || place->size != 0 || place->stays || place->kept_back;
    }
}

/* Whether the kind's answers to being struck begin with one for being struck down: then his script says how he goes. */
static bool goes_his_own_way(u8 enemy)
{
    const EnemyScript *script = BattleScriptOf(enemy);
    const ScriptPart *answer = &script_parts[script->first_part + script->turn_parts];

    return script->answer_parts != 0 && script_conditions[answer->first_condition].kind == CONDITION_STRUCK_DOWN;
}

/*
 * @routine C1:B762 BattleClearFallenEnemies
 * WHAT IT DOES: Shows those of the enemies just struck fall who were struck down, except the kinds whose script has its
 * own way to go.
 * HOW: The marks for falls that wait for the end of the turn are put aside meanwhile.
 */
Flow BattleClearFallenEnemies(void)
{
    enum { LOOK, FALL, SHOWN };
    struct { bool falls_later[ENEMIES]; } *k;
    FlowStep *step = FLOW_ENTER(k);
    unsigned i;

    if (step->at == LOOK) {
        memcpy(k->falls_later, enemy_falls, sizeof enemy_falls);
        memset(enemy_falls, 0, sizeof enemy_falls);
        any_enemy_falls = false;
        for (i = 0; i < fighters_struck.count; i++) {
            u8 fighter = fighters_struck.fighters[i];
            u8 enemy = fighter - FIRST_ENEMY;

            if (is_enemy(fighter) && !enemy_gone[enemy] && who_stands[fighter] == WHO_NONE && !enemy_kept_back[enemy]
                && !goes_his_own_way(enemy)) {
                enemy_falls[enemy] = true;
                enemy_gone[enemy] = true;
                any_enemy_falls = true;
                k->falls_later[enemy] = false;
            }
        }
        step->at = any_enemy_falls && !(battle_request.setup & SETUP_SHOW) ? FALL : SHOWN;
    }
    if (step->at == FALL && BattleGfxClearFallen() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    memcpy(enemy_falls, k->falls_later, sizeof enemy_falls);
    any_enemy_falls = false;
    for (i = 0; i < ENEMIES; i++) {
        any_enemy_falls |= enemy_falls[i];
    }
    return flow_done();
}
