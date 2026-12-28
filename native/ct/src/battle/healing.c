/* healing.c: giving hit points and magic points back, and draining them from one fighter into another. */
#include "battle/battle_attacks.h"
#include "battle/battle_party.h"

/*
 * @routine C1:DA37 BattleGiveBackPoints
 * WHAT IT DOES: Gives one target hit points, magic points or both.
 * HOW: HEALS_ALL gives as many as the target can have. Otherwise it is the figure times the rate for hit points, and
 * unless that is a multiple of 50, a number below the figure is added; of magic points it is ten times the rate.
 * A member gets at most 999 hit points. Magic points are a part of their own behind the hit points, and have the next
 * page when both are given.
 */
void BattleGiveBackPoints(const Attack *attack, u8 heals, u8 figure, u8 rate)
{
    enum { EVEN_FIGURE = 50, MAGIC_A_RATE = 10 };
    const Fighter *target = &fighters[attack->target];
    u8 page = attack->page;

    if (heals & HEALS_HP) {
        u32 points = target->hp_most;

        if (rate != HEALS_ALL) {
            points = (u32)figure * rate;
            if (points % EVEN_FIGURE != 0) {
                points += BattleRandomBetween(figure, 0);
            }
        }
        if (is_member(attack->target) && points > MOST_HIT_POINTS) {
            points = MOST_HIT_POINTS;
        }
        BattleEnterResult(attack->part, attack->target, -(s32)points, false);
        BattleShowPoints(page, attack->target, points, POINTS_HP_GAIN);
        page++;
    }
    if (heals & HEALS_MP) {
        u32 points = rate == HEALS_ALL ? target->mp_most : (u32)rate * MAGIC_A_RATE;

        BattleEnterResult(attack->part + 1, attack->target, -(s32)points, true);
        BattleShowPoints(page, attack->target, points, POINTS_MP_GAIN);
    }
}

/*
 * @routine C1:E77B BattleDrain
 * WHAT IT DOES: Takes hit points or magic points from the target and gives them to the attacker.
 * HOW: So many twentieths of what the target has as the step's strength says, and a number below a tenth of that and 3;
 * at least 1 and at most what the target has. The target also wakes and comes to his senses.
 */
void BattleDrain(const Attack *attack, bool of_magic, u8 page)
{
    const Fighter *target = &fighters[attack->target];
    u32 has = of_magic ? target->mp : target->hp;
    u32 points = has * attack->step.strength / 20;
    u32 range = points / 10 + 3;

    points += BattleRandomBetween((u16)(range < 256 ? range : 256), 0);
    if (points == 0) {
        points = 1;
    }
    if (points > has) {
        points = has;
    }
    BattleEnterResult(attack->part, attack->actor, -(s32)points, of_magic);
    BattleShowPoints(page, attack->actor, points, of_magic ? POINTS_MP_GAIN : POINTS_HP_GAIN);
    BattleEnterResult(attack->part, attack->target, (s32)points, of_magic);
    BattleShowPoints(page, attack->target, points, of_magic ? POINTS_MP_LOSS : POINTS_HP_LOSS);
    BattleWakeTarget(attack->target);
}
