#include "bt_gesture.h"

bool bt_gesture_step(bt_gesture_t *g, bool func, bool play)
{
    /* Match the PLAY press consumed by the combo latch. A plain PLAY
     * pressed first must keep its normal mapping, including its release. */
    if (play && !g->play_down && func) g->active = true;
    g->play_down = play;
    if (g->active && !(func && play)) {
        g->active = false;
        return true;
    }
    return false;
}
