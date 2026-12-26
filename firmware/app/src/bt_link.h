#ifndef BT_LINK_H
#define BT_LINK_H

#include <stdint.h>
#include <stdbool.h>
struct midi_msg;

void bt_link_suspend(void);
void bt_link_init(void);
bool bt_link_bt_is_on(void);
void bt_link_bt_on(void);
void bt_link_bt_off(void);
int bt_link_poll(void); /* +1 module ready, -1 unavailable, otherwise 0 */
bool bt_link_midi_ready(void);
void bt_link_send_midi(const struct midi_msg *m);
#ifdef CONFIG_FELDD_BT_LINK_HID
bool bt_link_hid_ready(void);
bool bt_link_send_hid(const uint8_t report[8]);
bool bt_link_tap_key(uint8_t modifiers, uint8_t usage);
#else
static inline void bt_link_send_hid(const uint8_t report[8]) { (void)report; }
#endif

#endif
