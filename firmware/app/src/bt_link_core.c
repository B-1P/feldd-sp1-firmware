#include "bt_link_core.h"
#include <string.h>

enum { CONTROL = 0x19, GROUP = 0xf0, MIDI = 1, HID = 2, PING = 3,
       LINK_STATE = 0x81, READY = 0x82 };
enum { CONNECTED = 1, MIDI_NOTIFY = 2, HID_NOTIFY = 4 };
static void refill_cc(struct bt_core *c);

enum bt_action bt_boot_step(struct bt_boot *boot, uint32_t now, bool ready)
{
    uint32_t elapsed = now - boot->started;
    /* One transition per scan. Allow one ms for clock truncation so each
     * hold lasts at least 10 ms even across a delayed scan or timer wrap. */
    if (boot->phase == BT_RESET_HELD && elapsed >= 11) {
        boot->phase = BT_STRAP_HELD;
        boot->started = now;
        return BT_RELEASE_RESET;
    }
    if (boot->phase == BT_STRAP_HELD && elapsed >= 11) {
        boot->phase = BT_WAIT_READY;
        boot->started = now;
        return BT_RELEASE_STRAP;
    }
    if (boot->phase == BT_WAIT_READY) {
        if (ready) {
            boot->phase = BT_ONLINE;
            return BT_UP;
        }
        if (elapsed >= 1500) {
            boot->phase = BT_OFF;
            return BT_FAIL;
        }
        if (!boot->ping_sent && elapsed >= 500) {
            boot->ping_sent = true;
            return BT_PING;
        }
    }
    return BT_WAIT;
}

bool bt_midi_ready(const struct bt_core *c)
{
    return c->ready && (c->flags & (CONNECTED | MIDI_NOTIFY)) == (CONNECTED | MIDI_NOTIFY);
}

/* WICED control header: type, opcode LE16, length LE16. Consume unknown
 * frames too: a byte in their payload must not look like a subscription. */
void bt_receive(struct bt_core *c, uint8_t byte, uint32_t now_ms)
{
    if (now_ms - c->last_rx > 30) {
        c->used = 0;
    }
    c->last_rx = now_ms;
    if (c->used < sizeof c->header) {
        if (!c->used && byte != CONTROL) return;
        c->header[c->used++] = byte;
        if (c->used < sizeof c->header) return;
        c->remaining = c->header[3] | ((uint16_t)c->header[4] << 8);
        if (c->remaining) return;
    } else {
        if (c->remaining == (c->header[3] | ((uint16_t)c->header[4] << 8))) c->first = byte;
        if (--c->remaining) return;
    }
    c->used = 0;
    if (c->header[2] != GROUP || c->header[4]) return;
    if (c->header[1] == READY) {
        /* PING can elicit another READY after a host has subscribed. */
        c->ready = true;
    } else if (c->header[1] == LINK_STATE && c->header[3]) {
        /* Don't replay old input after a disconnect or lost subscription. */
        unsigned lost = c->flags & ~c->first;
        if (lost & (CONNECTED | MIDI_NOTIFY)) c->pending_count = 0;
        if (lost & CONNECTED) {
            c->count = 0;
        } else if (lost & (MIDI_NOTIFY | HID_NOTIFY)) {
            /* Losing HID mustn't discard MIDI note-offs, or vice versa. */
            unsigned keep = 0;
            for (unsigned i = 0; i < c->count; ++i) {
                struct bt_frame *f = &c->queue[(c->head + i) % BT_QUEUE_SIZE];
                if ((f->bytes[1] == MIDI && (lost & MIDI_NOTIFY)) ||
                    (f->bytes[1] == HID && (lost & HID_NOTIFY))) continue;
                if (i != keep) c->queue[(c->head + keep) % BT_QUEUE_SIZE] = *f;
                keep++;
            }
            c->count = keep;
            refill_cc(c);
        }
        c->flags = c->first;
    }
}

static bool enqueue(struct bt_core *c, uint8_t op, const uint8_t *data, uint8_t len)
{
    if (c->count == BT_QUEUE_SIZE) return false;
    struct bt_frame *frame = &c->queue[(c->head + c->count++) % BT_QUEUE_SIZE];
    const uint8_t header[] = {CONTROL, op, GROUP, len, 0};
    memcpy(frame->bytes, header, sizeof header);
    if (len) memcpy(frame->bytes + sizeof header, data, len);
    frame->size = sizeof header + len;
    return true;
}

bool bt_queue_midi(struct bt_core *c, const struct midi_msg *m)
{
    if (!bt_midi_ready(c) || m->len < 1 || m->len > 3) return false;
    /* Preserve the latest fader positions while reserving room for panic,
     * note-offs and clock. Pedals and channel mode messages stay ordered. */
    if ((m->status & 0xf0) == 0xb0 && m->len == 3 && m->d1 < 120 &&
        (m->d1 < 64 || m->d1 > 69) && (c->count >= BT_QUEUE_SIZE - 64 || c->pending_count)) {
        unsigned i = 0;
        while (i < c->pending_count &&
               (c->pending[i].status != m->status || c->pending[i].d1 != m->d1)) ++i;
        if (i == sizeof(c->pending) / sizeof(c->pending[0])) return false;
        c->pending[i] = *m;
        if (i == c->pending_count) ++c->pending_count;
        return true;
    }
    const uint8_t bytes[] = {m->status, m->d1, m->d2};
    return enqueue(c, MIDI, bytes, m->len);
}

bool bt_hid_ready(const struct bt_core *c)
{
    /* Encryption is enforced by the module before HOGP notification. */
    return c->ready && (c->flags & (CONNECTED | HID_NOTIFY)) == (CONNECTED | HID_NOTIFY);
}

bool bt_queue_hid(struct bt_core *c, const uint8_t report[8])
{
    return bt_hid_ready(c) && enqueue(c, HID, report, 8);
}

bool bt_queue_ping(struct bt_core *c)
{
    return !c->ready && enqueue(c, PING, NULL, 0);
}

const struct bt_frame *bt_front(const struct bt_core *c)
{
    return c->count ? &c->queue[c->head] : NULL;
}

void bt_pop(struct bt_core *c)
{
    c->head = (c->head + 1) % BT_QUEUE_SIZE;
    c->count--;
    refill_cc(c);
}

static void refill_cc(struct bt_core *c)
{
    if (c->pending_count && c->count < BT_QUEUE_SIZE - 64) {
        struct midi_msg m = c->pending[0];
        --c->pending_count;
        memmove(c->pending, c->pending + 1, c->pending_count * sizeof m);
        const uint8_t bytes[] = {m.status, m.d1, m.d2};
        enqueue(c, MIDI, bytes, sizeof bytes);
    }
}
