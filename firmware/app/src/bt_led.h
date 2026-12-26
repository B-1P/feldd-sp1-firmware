#ifndef BT_LED_H
#define BT_LED_H
#include <stdint.h>

enum bt_led_pattern { BT_LED_NONE, BT_LED_ON, BT_LED_OFF, BT_LED_CONNECTED, BT_LED_UNAVAIL };
#define BT_LED_TICKS 48
uint8_t bt_led_mask(enum bt_led_pattern pattern, int tick);

#endif
