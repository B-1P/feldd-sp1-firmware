/*
 * kbd_hid.c — Keyboard-mode held-key state + pure boot-keyboard report builder.
 *
 * See kbd_hid.h for the contract and the auto-repeat rationale. This file is pure
 * C (no Zephyr / USB) so test_kbd_hid.c can exercise it on the host: a button held
 * across many scans keeps its key asserted; release clears it; two held buttons
 * report two keycodes; a held modifier stays asserted.
 */
#include "kbd_hid.h"

#include <string.h>

static int mac_profile(unsigned index)
{
    return index == 2 || index == 3;
}

/* Keep fractional travel across samples. Delta from the last completed
 * step gives a full step of hysteresis when reversing at a boundary. */
void kbd_fader_sample(struct kbd_faders *f, struct app_switch *app,
                      unsigned idx, uint8_t cc)
{
    if (idx >= 4 || cc > 127) return;
    int scale = idx < 2 ? 10 : mac_profile(f->profile) ? 16 : idx == 2 ? 20 : 50;
    int position = cc * scale;
    if (!(f->armed & (1u << idx))) {
        f->armed |= 1u << idx;
        f->anchor[idx] = position;
        return;
    }
    int steps = (position - f->anchor[idx]) / 127;
    if (idx >= 2 && (cc == 0 || cc == 127)) f->anchor[idx] = position;
    else f->anchor[idx] += steps * 127;
    if (!steps) return;
    if (idx < 2) {
        if (app->blocked) return;
        struct arrow_queue *q = app->active ? &app->arrows : &f->arrows;
        int travel = steps < 0 ? -steps : steps;
        /* One bit per queued step, oldest first, so crossing both faders
         * between reports doesn't cancel opposite-direction keypresses. */
        while (travel-- && q->count < 32) {
            q->bits |= (uint32_t)idx << q->count++;
        }
    } else if (!app->active) {
        int pending = f->levels[idx - 2] + steps;
        f->levels[idx - 2] = pending > scale ? scale : pending < -scale ? -scale : pending;
    }
}

static int pop_arrow(struct arrow_queue *q)
{
    int key = (q->bits & 1) ? 0x4f : 0x50;
    q->bits >>= 1;
    q->count--;
    return key;
}

/* Plain cursor arrows must never inherit the level shortcuts' modifiers. */
int kbd_fader_next(struct kbd_faders *f, uint32_t now, uint8_t *modifiers)
{
    if (now - f->last_tap < 24) return 0;
    if (f->arrows.count) {
        *modifiers = 0;
        f->last_tap = now;
        return pop_arrow(&f->arrows);
    }
    unsigned i = f->next;
    if (!f->levels[i]) i ^= 1;
    if (!f->levels[i]) return 0;
    int up = f->levels[i] > 0;
    f->levels[i] += up ? -1 : 1;
    f->last_tap = now;
    f->next = i ^ 1;
    /* Ctrl+Alt+Shift plus F1/F2 (brightness), F8/F9 (volume). */
    *modifiers = 7;
    return (i ? 0x41 : 0x3a) + up;
}

void app_switch_step(struct app_switch *s, const struct kbd_state *keys,
                     unsigned profile_index, enum mac_route route,
                     int cancel, mac_send_fn send)
{
    uint8_t report[KBD_REPORT_LEN] = {0};
    /* Profiles 3 and 4 are Mac, independent of their layer or display name. */
    uint8_t modifier = mac_profile(profile_index) ? 0x08 : 0x04;
    int down = keys->held[4];
    int pressed = down && !s->down;
    s->down = down;
    if (cancel || !route || s->blocked || (s->active && pressed) ||
        (s->active && (s->route != route || s->profile != profile_index))) {
        /* Never transfer a held modifier to a different host. Retry a full
         * queue on the original route, but don't replay after disconnect. */
        if (s->modifier && !send(s->route, report) && route == s->route) {
            s->blocked = 1;
            return;
        }
        *s = (struct app_switch){.active = down, .blocked = down, .down = down};
        return;
    }

    report[0] = modifier;
    if (!s->active) {
        if (!pressed) return;
        report[2] = 0x2b;  /* Tab once, then retain only Alt/Command. */
    } else if (keys->held[5] || keys->held[7]) {
        report[2] = 0x4f;  /* Right */
    } else if (keys->held[6] || keys->held[8]) {
        report[2] = 0x50;  /* Left */
    } else if (!s->key && s->arrows.count) {
        report[2] = pop_arrow(&s->arrows);
    }
    if (s->active && s->key == report[2]) return;
    s->active = 1;
    if (!send(route, report)) {
        s->blocked = 1;
        return;
    }
    s->route = route;
    s->profile = profile_index;
    s->modifier = modifier;
    s->key = report[2];
}

/* US keyboard usages for "/model" and Return. Emit one edge per scan,
 * not a blocking burst. Never continue a partial command on a new host. */
static const uint8_t model_keys[] = {0x38, 0x10, 0x12, 0x07, 0x08, 0x0f, 0x28};

void mac_keys_step(struct mac_keys *s, const struct kbd_state *keys,
                   enum mac_layout layout, enum mac_route route,
                   uint32_t now, int cancel, mac_send_fn send)
{
    uint8_t out[KBD_REPORT_LEN] = {0};
    int held = kbd_state_any_held(keys);
    int rocker = 0;
    for (int i = 5; i <= 8; ++i) {
        if (keys->held[i]) rocker = i;
    }
    if (cancel || !route || !layout || (s->layout && (layout != s->layout || route != s->route)) ||
        (s->model && (held || now - s->since > 500))) {
        if (s->route && (s->last[0] || s->last[2])) send(s->route, out);
        *s = (struct mac_keys){.layout = layout, .route = route, .blocked = held};
        return;
    }
    s->layout = layout;
    s->route = route;
    if (s->blocked) {
        s->blocked = held;
    } else if (s->model) {
        unsigned edge = s->model - 1;
        uint32_t delay = edge == 12 ? 160 : 32;
        if (now - s->since < delay) return;
        if (!(edge & 1)) out[2] = model_keys[edge / 2];
        if (++s->model > 2 * sizeof model_keys) s->model = 0;
        s->since = now;
    } else if (s->clear || keys->held[2]) {
        if (rocker || keys->held[0] || keys->held[1] || keys->held[3] || keys->held[4]) {
            s->blocked = 1;
            s->clear = 0;
        } else if (!s->clear) {
            s->clear = 1;
            s->since = now;
        } else if (!keys->held[2]) {
            uint32_t duration = now - s->since;
            s->clear = 0;
            if (duration >= 650 && duration < 5000) {
                s->model = 1;
                s->since = now;
            } else if (duration < 650) {
                out[0] = layout == MAC_CLI ? 1 : 8;
                out[2] = layout == MAC_CLI ? 0x18 : 0x2a;
            }
        }
    } else if (keys->held[3]) {
        /* Pulse Tab/Down, then keep only Control down for Claude desktop.
         * Rocker presses pulse Tab again; T3 release commits the selection. */
        if (!s->session) {
            out[0] = 1;
            out[2] = layout == MAC_CLI ? 0x51 : 0x2b;
            s->session = 1;
        } else if (layout == MAC_DESKTOP) {
            out[0] = 1;
            if (rocker && rocker != s->rocker && !s->last[2]) {
                if (rocker == 6 || rocker == 8) out[0] |= 2;
                out[2] = 0x2b;
            }
        }
    } else if (s->session) {
        s->blocked = held;
    } else {
        kbd_build_report(keys, out);
    }
    if (!keys->held[3]) s->session = 0;
    s->rocker = rocker;
    if (!memcmp(out, s->last, sizeof out)) return;
    if (send(route, out)) {
        memcpy(s->last, out, sizeof out);
    } else {
        /* Abort on backpressure; retry only the all-up report. */
        s->clear = s->model = s->session = 0;
        s->blocked = 1;
    }
}

/* Require a clean press and a quiet release window. Once another button
 * participates, releasing it before Fn cannot turn the combo into Enter. */
int kbd_enter_step(struct kbd_tap *s, uint32_t now, int down, int eligible)
{
    if (down) {
        if (!s->down) {
            s->since = now;
            s->blocked = s->pending;
            s->pending = 0;
            s->down = 1;
        }
        if (!eligible || now - s->since > 300) s->blocked = 1;
    } else if (s->down) {
        uint32_t duration = now - s->since;
        s->down = 0;
        s->pending = eligible && !s->blocked && duration >= 40 && duration <= 300;
        s->since = now;
    } else if (s->pending) {
        if (!eligible) s->pending = 0;
        else if (now - s->since >= 48) {
            s->pending = 0;
            return now - s->since < 150;
        }
    }
    return 0;
}

void kbd_state_reset(struct kbd_state *s)
{
    if (!s) {
        return;
    }
    memset(s, 0, sizeof(*s));
}

void kbd_state_press(struct kbd_state *s, int idx, uint8_t modifiers, uint8_t keycode)
{
    if (!s || idx < 0 || idx >= KBD_NUM_BUTTONS) {
        return;
    }
    s->held[idx] = 1;
    s->mod[idx]  = modifiers;
    s->key[idx]  = keycode;
}

void kbd_state_release(struct kbd_state *s, int idx)
{
    if (!s || idx < 0 || idx >= KBD_NUM_BUTTONS) {
        return;
    }
    s->held[idx] = 0;
    /* Leave key/mod as-is; held=0 is what gates them out of the report. */
}

int kbd_state_any_held(const struct kbd_state *s)
{
    if (!s) {
        return 0;
    }
    for (int i = 0; i < KBD_NUM_BUTTONS; i++) {
        if (s->held[i]) {
            return 1;
        }
    }
    return 0;
}

void kbd_build_report(const struct kbd_state *s, uint8_t out[KBD_REPORT_LEN])
{
    memset(out, 0, KBD_REPORT_LEN);
    if (!s) {
        return;
    }

    uint8_t mods = 0;
    uint8_t keys[KBD_MAX_KEYS];
    int nkeys = 0;
    int overflow = 0;

    for (int i = 0; i < KBD_NUM_BUTTONS; i++) {
        if (!s->held[i]) {
            continue;
        }
        /* Held modifiers always stay asserted, even for a modifier-only key. */
        mods |= s->mod[i];

        uint8_t k = s->key[i];
        if (k == 0) {
            continue;   /* unbound / modifier-only: no keycode slot */
        }
        /* Collapse duplicates (same usage on two held buttons -> one slot). */
        int dup = 0;
        for (int j = 0; j < nkeys; j++) {
            if (keys[j] == k) {
                dup = 1;
                break;
            }
        }
        if (dup) {
            continue;
        }
        if (nkeys < KBD_MAX_KEYS) {
            keys[nkeys++] = k;
        } else {
            overflow = 1;   /* more than 6 distinct keys held */
        }
    }

    out[0] = mods;   /* byte 1 (reserved) already zeroed by memset */

    if (overflow) {
        /* Boot-protocol NKRO overflow: fill all 6 keycode slots with 0x01
         * (ErrorRollOver), per the HID spec, while still reporting modifiers. */
        for (int j = 0; j < KBD_MAX_KEYS; j++) {
            out[2 + j] = 0x01;
        }
    } else {
        for (int j = 0; j < nkeys; j++) {
            out[2 + j] = keys[j];
        }
    }
}
