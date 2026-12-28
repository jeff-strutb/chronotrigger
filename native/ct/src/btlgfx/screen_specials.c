/*
 * screen_specials.c: the special effects. One opcode of the screen's scripts does something else for each value of its
 * operand: work that only one effect of the game needs, or two.
 */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"
#include "data/field_numbers_tables.h"

typedef void SpecialEffect(ScreenScript *own);

/* ---- the colour band ---- */

/*
 * @routine CD:2D51 BattleGfxDrawColorBand
 * WHAT IT DOES: Draws three bands of the fixed colour over the picture, blue, green and red, each brightest in its
 *   middle.
 * HOW: 32 lines a band. The strength goes from 0 to 30 in steps of 2 and back again, less a number that goes down by
 *   one each time, so that the bands fade in.
 */
static void BattleGfxDrawColorBand(u8 layers)
{
    static const u8 parts[] = { TINT_BLUE, TINT_GREEN, TINT_RED };

    if (colour_band_dimming != 0) {
        colour_band_dimming--;
    }
    for (unsigned line = 0; line < BAND_LINES; line++) {
        unsigned within = line % BAND_THIRD;
        unsigned height = 2 * (within < BAND_THIRD / 2 ? within : BAND_THIRD - 1 - within);

        colour_band[line] = (Tint){
            .parts = parts[line / BAND_THIRD],
            .strength = (u8)(height > colour_band_dimming ? height - colour_band_dimming : 0)
        };
    }
    colour_band_layers = layers;
}

/*
 * @routine CD:2D4A BattleGfxSpecialBandFull
 * WHAT IT DOES: Puts the colour band over the effect's layer at its full strength.
 */
static void BattleGfxSpecialBandFull(ScreenScript *own)
{
    (void)own;
    colour_band_dimming = 0;
    BattleGfxDrawColorBand(SHOW_3);
}

/*
 * @routine CD:2D44 BattleGfxSpecialBandGrow
 * WHAT IT DOES: Lets the colour band grow brighter over the effect's layer.
 */
static void BattleGfxSpecialBandGrow(ScreenScript *own)
{
    (void)own;
    BattleGfxDrawColorBand(SHOW_3);
}

/*
 * @routine CD:2D39 BattleGfxSpecialBandOnSprites
 * WHAT IT DOES: Lets the colour band grow brighter over the effect's layer and the sprites.
 * HOW: It sets a variable of the action's animation script too: the parts of Aura Whirl and Aura Beam that move the
 *   figures wait for it, and would wait for ever.
 */
static void BattleGfxSpecialBandOnSprites(ScreenScript *own)
{
    enum { BAND_IS_THERE = 26 };

    (void)own;
    script.variables[BAND_IS_THERE] = 1;
    BattleGfxDrawColorBand(SHOW_3 | SHOW_SPRITES);
}

/*
 * @routine CD:2D1F BattleGfxSpecialBandScroll
 * WHAT IT DOES: Moves the colour band up by one line. What leaves one colour's part comes into the next, and the first
 *   line comes in at the end.
 */
static void BattleGfxSpecialBandScroll(ScreenScript *own)
{
    Tint first = colour_band[0];

    (void)own;
    memmove(&colour_band[0], &colour_band[1], (BAND_LINES - 1) * sizeof colour_band[0]);
    colour_band[BAND_LINES - 1] = first;
}

/*
 * @routine CD:2B45 BattleGfxSpecialBandBlack
 * WHAT IT DOES: Makes the colour band black.
 */
static void BattleGfxSpecialBandBlack(ScreenScript *own)
{
    (void)own;
    for (unsigned line = 0; line < BAND_LINES; line++) {
        colour_band[line] = (Tint){ .parts = TINT_RED | TINT_GREEN | TINT_BLUE, .strength = 0 };
    }
}

/* ---- the first triangle ---- */

static void set_corners(FinePoint first, FinePoint second, FinePoint third)
{
    FinePoint *corners = screen_triangles[0].corners;

    corners[0] = first;
    corners[1] = second;
    corners[2] = third;
}

/*
 * @routine CD:2CF5 BattleGfxSpecialClosedCone
 * WHAT IT DOES: Sets the triangle to a line down the middle of the screen: a cone of light that is still shut.
 */
static void BattleGfxSpecialClosedCone(ScreenScript *own)
{
    const FinePoint foot = { SCREEN_WIDTH / 2, SHAPES_FOOT };

    (void)own;
    set_corners((FinePoint){ SCREEN_WIDTH / 2, 0 }, foot, foot);
}

/*
 * @routine CD:2D0C BattleGfxSpecialOpenCone
 * WHAT IT DOES: Opens the cone a little: its two lower corners move 2 dots away from the middle each.
 */
static void BattleGfxSpecialOpenCone(ScreenScript *own)
{
    (void)own;
    screen_triangles[0].corners[1].x += 2;
    screen_triangles[0].corners[2].x -= 2;
}

/*
 * @routine CD:2CB3 BattleGfxSpecialRotateCorners
 * WHAT IT DOES: Passes the triangle's corners on: the first becomes the second, the second the third, the third the
 *   first.
 */
static void BattleGfxSpecialRotateCorners(ScreenScript *own)
{
    const FinePoint *corners = screen_triangles[0].corners;

    (void)own;
    set_corners(corners[2], corners[0], corners[1]);
}

/*
 * @routine CD:2C98 BattleGfxSpecialTriangleFromLeft
 * WHAT IT DOES: Sets the triangle to one that points to the right, with a side along the left edge of the screen.
 */
static void BattleGfxSpecialTriangleFromLeft(ScreenScript *own)
{
    (void)own;
    set_corners((FinePoint){ 0, 1 }, (FinePoint){ 0, 159 }, (FinePoint){ 192, 80 });
}

/*
 * @routine CD:2C8B BattleGfxSpecialCloseInTwo
 * WHAT IT DOES: Moves the triangle's first corner down and the second up, by 2 lines each.
 */
static void BattleGfxSpecialCloseInTwo(ScreenScript *own)
{
    (void)own;
    screen_triangles[0].corners[0].y += 2;
    screen_triangles[0].corners[1].y -= 2;
}

/*
 * @routine CD:2C7F BattleGfxSpecialClearAngles
 * WHAT IT DOES: Sets the angles of the three corners to 0, for both triangles.
 */
static void BattleGfxSpecialClearAngles(ScreenScript *own)
{
    (void)own;
    for (unsigned triangle = 0; triangle < COUNT(screen_triangles); triangle++) {
        for (unsigned corner = 0; corner < COUNT(screen_triangles[0].angles); corner++) {
            screen_triangles[triangle].angles[corner] = 0;
        }
    }
}

/* ---- the effect's layer ---- */

/*
 * @routine CD:2CDC BattleGfxSpecialClearRipple
 * WHAT IT DOES: Puts all lines of the layer back that a ripple has moved, and lets the waves begin anew.
 */
static void BattleGfxSpecialClearRipple(ScreenScript *own)
{
    (void)own;
    for (int line = battle_first_line(); line <= battle_last_line(); line++) {
        *effect_line_scroll(line) = (LineScroll){ 0, 0 };
    }
    wave_angle = 0;
}

/*
 * @routine CD:2BA8 BattleGfxSpecialLayerCurveDown, CD:2BD2 BattleGfxSpecialLayerCurveUp
 * WHAT IT DOES: Moves the script's layer down or up the screen by the next step of a table, such as a bounce that dies
 *   away. At the table's end it stays where it is.
 * HOW: The scroll goes the other way than the picture. Each script has its own place in the table.
 */
static int fall_step(ScreenScript *own)
{
    return own->curve_step < FALL_STEPS ? fall_curve[own->curve_step++] : 0;
}

static void BattleGfxSpecialLayerCurveDown(ScreenScript *own)
{
    own->moved_y = (s16)(own->moved_y - fall_step(own));
}

static void BattleGfxSpecialLayerCurveUp(ScreenScript *own)
{
    own->moved_y = (s16)(own->moved_y + fall_step(own));
}

/*
 * @routine CD:2AC6 BattleGfxSpecialLinesDrift, CD:2AAF BattleGfxLoosenLine
 * WHAT IT DOES: Lets the lines of the picture drift off to one side, more and more of them.
 * HOW: Each time three more lines are chosen by the table of random numbers, and every one chosen so far moves 16 dots.
 *   A line may be chosen twice.
 */
static void BattleGfxSpecialLinesDrift(ScreenScript *own)
{
    enum { LOOSENED = 3, DRIFT = 16 };

    (void)own;
    for (unsigned n = 0; n < LOOSENED; n++) {
        line_drifts_on[random_numbers[wave_clock++]] = true;    /* the clock goes round, as the table does */
    }
    for (unsigned line = 0; line < DRIFT_LINES; line++) {
        if (line_drifts_on[line]) {
            line_drifts[line] = (s16)(line_drifts[line] - DRIFT);
        }
    }
}

/*
 * @routine CD:2AEF BattleGfxSpecialLinesReset
 * WHAT IT DOES: Puts all those lines back in their places.
 */
static void BattleGfxSpecialLinesReset(ScreenScript *own)
{
    (void)own;
    memset(line_drifts, 0, sizeof line_drifts);
    memset(line_drifts_on, 0, sizeof line_drifts_on);
}

/* ---- windows that sway ---- */

/*
 * @routine CD:2B69 BattleGfxSpecialWaveTable
 * WHAT IT DOES: Gets the waves ready for windows that sway: four of them down 256 lines, 11 dots high.
 */
static void BattleGfxSpecialWaveTable(ScreenScript *own)
{
    enum { HEIGHT = 12, WAVES = 4 };

    (void)own;
    for (unsigned line = 0; line < COUNT(edge_waves); line++) {
        u8 angle = (u8)(line * WAVES);
        int way = battle_sines[angle] * HEIGHT >> 8;

        edge_waves[line] = (s8)(angle >= HALF_TURN ? -way : way);
    }
}

/*
 * @routine CD:2B64 BattleGfxSpecialWindowWaves
 * WHAT IT DOES: Lets the edges of the windows sway in those waves.
 */
static void BattleGfxSpecialWindowWaves(ScreenScript *own)
{
    (void)own;
    BattleGfxBendWindows();
}

/* ---- colours ---- */

/*
 * @routine CD:2A97 BattleGfxSpecialSpritesWhite
 * WHAT IT DOES: Turns the colours of three palettes of the sprites white.
 */
static void BattleGfxSpecialSpritesWhite(ScreenScript *own)
{
    (void)own;
    BattleGfxWhiteUpperSprites();
}

/*
 * @routine CD:2A9C BattleGfxSpecialAllWhite
 * WHAT IT DOES: Turns the place's colours and three palettes of the sprites white.
 */
static void BattleGfxSpecialAllWhite(ScreenScript *own)
{
    (void)own;
    BattleGfxWhiteScene();
}

/*
 * @routine CD:2AA5 BattleGfxSpecialColorsAway
 * WHAT IT DOES: Moves the place's colours away, with the changes that run on them, and leaves black where they were.
 */
static void BattleGfxSpecialColorsAway(ScreenScript *own)
{
    (void)own;
    BattleGfxMoveScenePalettes();
}

/*
 * @routine CD:2AAA BattleGfxSpecialOtherColors
 * WHAT IT DOES: Gives the place other colours, and moves the changes that run on them as well.
 */
static void BattleGfxSpecialOtherColors(ScreenScript *own)
{
    (void)own;
    BattleGfxLoadScenePalettes();
}

/*
 * @routine CD:2B27 BattleGfxSpecialFreeColors
 * WHAT IT DOES: Lets a special enemy's colours, which lie among the place's, be changed with those from now on, and
 *   turns the last two changes of colours to just these.
 */
static void BattleGfxSpecialFreeColors(ScreenScript *own)
{
    enum { CHANGES = 2 };

    (void)own;
    special_enemy.ends = true;
    for (unsigned slot = MOVING_COLOURS - CHANGES; slot < MOVING_COLOURS; slot++) {
        moving_colours[slot].first = special_enemy.first_colour;
        moving_colours[slot].count = (u8)(SPRITE_COLOURS - special_enemy.first_colour);
    }
}

/* ---- the fighters ---- */

/*
 * @routine CD:2A8B BattleGfxSpecialCountEnemies
 * WHAT IT DOES: Takes all enemies off the picture.
 */
static void BattleGfxSpecialCountEnemies(ScreenScript *own)
{
    (void)own;
    for (unsigned enemy = 0; enemy < ENEMIES; enemy++) {
        if (enemy_figure(enemy)->hiding == FIGURE_SEEN) {
            enemy_figure(enemy)->hiding = FIGURE_HIDDEN;
        }
    }
}

/*
 * @routine CD:2B5C BattleGfxSpecialNoDissolve
 * WHAT IT DOES: Lets the fighter that the effect was started for go without dissolving when it is taken out of the
 *   battle.
 */
static void BattleGfxSpecialNoDissolve(ScreenScript *own)
{
    (void)own;
    if (screen_effect.dissolving < FIGHTERS) {
        figures[screen_effect.dissolving].priority = 0;
    }
}

/*
 * @routine CD:2BFC BattleGfxSpecialSpritesInFront
 * WHAT IT DOES: Draws a picture of large sprites that goes with the script's layer, before all fighters. It is the
 *   first of the action's own.
 * HOW: The layer's scroll is its place. Scroll goes round: across after 256 dots and down after 512. The picture
 *   stands on the right while its middle is on the screen there, else it comes in from the left.
 */
static void BattleGfxSpecialSpritesInFront(ScreenScript *own)
{
    enum { PIECES = 16, HALF_PIECE = 8, IN_FRONT = 3, ROUND_ACROSS = 256, ROUND_DOWN = 512 };
    const EffectLayout *layout = effect_layout(action_look.layouts, 0);
    unsigned count = layout->count < PIECES ? layout->count : PIECES;
    int x = (own->layer_x + own->moved_x) & (ROUND_ACROSS - 1), y = own->layer_y + own->moved_y;
    int least = ROUND_ACROSS, most = 0;
    Sprite sprites[PIECES];

    for (unsigned n = 0; n < count; n++) {
        int across = effect_pieces[layout->first + n].x;

        least = across < least ? across : least;
        most = across > most ? across : most;
    }
    if (x + (least + most) / 2 + HALF_PIECE >= ROUND_ACROSS) {
        x -= ROUND_ACROSS;
    }
    for (unsigned n = 0; n < count; n++) {
        const EffectPiece *piece = &effect_pieces[layout->first + n];
        int down = (y + piece->y) & (ROUND_DOWN - 1);

        sprites[n] = (Sprite){
            .x = (s16)(x + piece->x), .y = (s16)(down < ROUND_DOWN / 2 ? down : down - ROUND_DOWN),
            .tile = (u16)(EFFECT_TILES + piece->tile), .palette = piece->palette, .priority = IN_FRONT,
            .hflip = piece->hflip, .vflip = piece->vflip, .large = true, .shown = true
        };
    }
    battle_sprites_in_front(sprites, count);
}

/* ---- counts and signals ---- */

/*
 * @routine CD:2B05 BattleGfxSpecialPresetCounters
 * WHAT IT DOES: Sets the count that shrinking waves go by to 96 and the frames' to 64, so that a wave that runs with
 *   the frames begins at its crest.
 */
static void BattleGfxSpecialPresetCounters(ScreenScript *own)
{
    (void)own;
    wave_count = 0x60;
    wave_clock = 0;
    battle_screen.frames = QUARTER_TURN;
}

/*
 * @routine CD:2B12 BattleGfxSpecialKeepPointDown
 * WHAT IT DOES: Keeps the action's first point between the lines 49 and 212.
 */
static void BattleGfxSpecialKeepPointDown(ScreenScript *own)
{
    enum { HIGHEST = 49 };
    Point *point = &action_show.points[0];

    (void)own;
    if (point->y < HIGHEST) {
        point->y = HIGHEST;
    } else if (point->y > SHAPES_FOOT) {
        point->y = SHAPES_FOOT;
    }
}

/*
 * @routine CD:2AA1 BattleGfxSpecialSignal
 * WHAT IT DOES: Gives the signal that the other script waits for.
 */
static void BattleGfxSpecialSignal(ScreenScript *own)
{
    (void)own;
    screen_effect.signal = true;
}

/* ---- all of them ---- */

/*
 * @routine CD:2A4A BattleGfxScreenSpecial
 * WHAT IT DOES: Does one of the 29 special effects. The operand is its number.
 */
void BattleGfxScreenSpecial(ScreenScript *own, const u8 *operands)
{
    static SpecialEffect *const effects[] = {
        BattleGfxSpecialBandFull, BattleGfxSpecialBandScroll, BattleGfxSpecialClosedCone, BattleGfxSpecialOpenCone,
        BattleGfxSpecialClearRipple, BattleGfxSpecialRotateCorners, BattleGfxSpecialTriangleFromLeft,
        BattleGfxSpecialCloseInTwo, BattleGfxSpecialClearAngles, BattleGfxSpecialSpritesInFront,
        BattleGfxSpecialLayerCurveUp, BattleGfxSpecialLayerCurveDown, BattleGfxSpecialWaveTable,
        BattleGfxSpecialWindowWaves, BattleGfxSpecialBandGrow, BattleGfxSpecialNoDissolve, BattleGfxSpecialBandBlack,
        BattleGfxSpecialFreeColors, BattleGfxSpecialKeepPointDown, BattleGfxSpecialBandOnSprites,
        BattleGfxSpecialPresetCounters, BattleGfxSpecialLinesReset, BattleGfxSpecialLinesDrift,
        BattleGfxSpecialOtherColors, BattleGfxSpecialColorsAway, BattleGfxSpecialSignal, BattleGfxSpecialAllWhite,
        BattleGfxSpecialCountEnemies, BattleGfxSpecialSpritesWhite
    };
    _Static_assert(COUNT(effects) == 29, "as many as the scripts know");

    if (operands[0] < COUNT(effects)) {
        effects[operands[0]](own);
    }
}
