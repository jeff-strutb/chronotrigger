/* picture_fade.c: the menus' picture comes up out of the dark and goes back into it. */
#include "menu/menu_core.h"

enum { BRIGHTEST = 15, FADE_STEP = 2 };

/*
 * @routine C2:83B2 MenuStartFadeIn
 * WHAT IT DOES: Has a screen come up out of the dark while its steps already run.
 */
void MenuStartFadeIn(void)
{
    MenuTaskStart(SLOT_FADE, TASK_FADE_IN);
}

/*
 * @routine C2:83BD MenuFadeInTask
 * @routine C2:83D0 MenuFade
 * WHAT IT DOES: The task that makes the picture brighter, two steps a frame, until it is full.
 */
Flow MenuFadeInTask(void)
{
    enum { STILL_DARK, BRIGHTER };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case STILL_DARK:
        step->at = BRIGHTER;
        return flow_wait();
    case BRIGHTER:
        picture.brightness += FADE_STEP;
        if (picture.brightness < BRIGHTEST) {
            return flow_wait();
        }
        picture.brightness = BRIGHTEST;
    }
    return flow_done();
}

/*
 * @routine C2:83CA MenuFadeOut
 * WHAT IT DOES: Lets the picture go dark, two steps a frame; the last one is seen for a frame.
 */
Flow MenuFadeOut(void)
{
    enum { DARKER, DARK };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DARKER:
        /* Confirm can arrive while this screen is still fading in. Only one fade can own the brightness. */
        MenuTasksStop(SLOT_BIT(SLOT_FADE));
        if (picture.brightness > FADE_STEP) {
            picture.brightness -= FADE_STEP;
            return flow_wait();
        }
        picture.brightness = 0;
        step->at = DARK;
        return flow_wait();
    }
    return flow_done();
}
