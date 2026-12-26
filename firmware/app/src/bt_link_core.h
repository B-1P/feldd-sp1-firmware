#ifndef BT_LINK_CORE_H
#define BT_LINK_CORE_H

#include <stdbool.h>
#include <stdint.h>
#include "mapping.h"

#define BT_QUEUE_SIZE 96
enum bt_phase { BT_OFF, BT_RESET_HELD, BT_STRAP_HELD, BT_WAIT_READY, BT_ONLINE };
enum bt_action { BT_WAIT, BT_RELEASE_RESET, BT_RELEASE_STRAP, BT_PING, BT_UP, BT_FAIL };
struct bt_boot {
    enum bt_phase phase;
    uint32_t started;
    bool ping_sent;
};

enum bt_action bt_boot_step(struct bt_boot *boot, uint32_t now, bool ready);

struct bt_frame {
    uint8_t bytes[5 + 8];
    uint8_t size;
};

struct bt_core {
    bool ready;
    uint8_t flags;
    uint8_t header[5], used, first;
    uint16_t remaining;
    uint32_t last_rx;
    struct bt_frame queue[BT_QUEUE_SIZE];
    unsigned head, count;
    struct midi_msg pending[32]; /* four faders across eight layers */
    unsigned pending_count;
};

void bt_receive(struct bt_core *c, uint8_t byte, uint32_t now_ms);
bool bt_midi_ready(const struct bt_core *c);
bool bt_hid_ready(const struct bt_core *c);
bool bt_queue_midi(struct bt_core *c, const struct midi_msg *m);
bool bt_queue_hid(struct bt_core *c, const uint8_t report[8]);
bool bt_queue_ping(struct bt_core *c);
const struct bt_frame *bt_front(const struct bt_core *c);
void bt_pop(struct bt_core *c);

#endif
