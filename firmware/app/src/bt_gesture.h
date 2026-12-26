#ifndef BT_GESTURE_H
#define BT_GESTURE_H
#include <stdbool.h>

typedef struct {
    bool play_down;
    bool active;
} bt_gesture_t;

bool bt_gesture_step(bt_gesture_t *g, bool func, bool play);

#endif
