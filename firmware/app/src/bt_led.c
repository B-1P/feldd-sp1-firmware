#include "bt_led.h"

uint8_t bt_led_mask(enum bt_led_pattern pattern, int tick)
{
    if (tick < 0 || tick >= BT_LED_TICKS) return 0;
    switch (pattern) {
    case BT_LED_ON:        return 1u << (tick / 12);
    case BT_LED_OFF:       return 8u >> (tick / 12);
    case BT_LED_CONNECTED: return tick % 24 < 12 ? 15 : 0;
    case BT_LED_UNAVAIL:   return tick % 16 < 8 ? 15 : 0;
    default:               return 0;
    }
}
