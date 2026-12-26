#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kbd_hid.h"

/* HID usages used in the tests (values per the boot-keyboard usage table). */
#define K_A   0x04
#define K_B   0x05
#define K_C   0x06
#define K_D   0x07
#define K_E   0x08
#define K_F   0x09
#define K_G   0x0A
#define MOD_LSHIFT 0x02
#define MOD_LCTRL  0x01

static void report_of(const struct kbd_state *s, uint8_t out[KBD_REPORT_LEN])
{
    kbd_build_report(s, out);
}

/* THE BUG-FIX INVARIANT: a button held across many scans keeps its key asserted
 * in EVERY report (the OS then auto-repeats). Release clears it (all-zero key-up). */
static void t_hold_across_scans_then_release(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);

    /* press edge: A goes down */
    kbd_state_press(&s, 1, 0, K_A);

    uint8_t r[KBD_REPORT_LEN];
    /* simulate many control-loop scans while the button stays held */
    for (int scan = 0; scan < 50; scan++) {
        report_of(&s, r);
        assert(r[0] == 0);       /* no modifier */
        assert(r[1] == 0);       /* reserved */
        assert(r[2] == K_A);     /* A still asserted */
        assert(r[3] == 0 && r[4] == 0 && r[5] == 0 && r[6] == 0 && r[7] == 0);
        assert(kbd_state_any_held(&s) == 1);
    }

    /* release edge: A comes up -> all-zero key-up */
    kbd_state_release(&s, 1);
    report_of(&s, r);
    uint8_t zero[KBD_REPORT_LEN] = {0};
    assert(memcmp(r, zero, KBD_REPORT_LEN) == 0);
    assert(kbd_state_any_held(&s) == 0);
}

/* Two simultaneously-held buttons report two keycodes; releasing one leaves the
 * other asserted (no all-keys-up while a key is still held = no stuck/dropped). */
static void t_two_held_keys(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);

    kbd_state_press(&s, 1, 0, K_A);
    kbd_state_press(&s, 2, 0, K_B);

    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    /* both present (order = button index order: A then B) */
    assert(r[2] == K_A && r[3] == K_B);
    assert(r[4] == 0);

    /* release A only -> B remains asserted */
    kbd_state_release(&s, 1);
    report_of(&s, r);
    assert(r[2] == K_B && r[3] == 0);
    assert(kbd_state_any_held(&s) == 1);

    /* release B -> all up */
    kbd_state_release(&s, 2);
    report_of(&s, r);
    uint8_t zero[KBD_REPORT_LEN] = {0};
    assert(memcmp(r, zero, KBD_REPORT_LEN) == 0);
}

/* Held modifiers stay asserted while held, and a modifier-only button (key=0)
 * contributes its modifier but no keycode (like a real Shift key). */
static void t_modifiers(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);

    /* a Shift-only button (modifier, no key) */
    kbd_state_press(&s, 3, MOD_LSHIFT, 0x00);
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    assert(r[0] == MOD_LSHIFT);
    assert(r[2] == 0);   /* no keycode from a modifier-only key */

    /* now also hold Ctrl+A on another button -> mods OR together, A asserted */
    kbd_state_press(&s, 4, MOD_LCTRL, K_A);
    report_of(&s, r);
    assert(r[0] == (MOD_LSHIFT | MOD_LCTRL));
    assert(r[2] == K_A);

    /* release the Ctrl+A button -> Shift modifier still held, A gone */
    kbd_state_release(&s, 4);
    report_of(&s, r);
    assert(r[0] == MOD_LSHIFT);
    assert(r[2] == 0);

    /* release the Shift button -> clean */
    kbd_state_release(&s, 3);
    report_of(&s, r);
    assert(r[0] == 0);
    assert(kbd_state_any_held(&s) == 0);
}

/* Same usage bound to two held buttons collapses to a single keycode slot. */
static void t_duplicate_keys_collapse(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);
    kbd_state_press(&s, 1, 0, K_A);
    kbd_state_press(&s, 2, 0, K_A);
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    assert(r[2] == K_A && r[3] == 0);   /* one slot, not two */
    /* releasing only one of them keeps A asserted (the other still holds it) */
    kbd_state_release(&s, 1);
    report_of(&s, r);
    assert(r[2] == K_A);
    kbd_state_release(&s, 2);
    report_of(&s, r);
    assert(r[2] == 0);
}

/* More than 6 distinct keys held -> boot-protocol ErrorRollOver (all 6 slots
 * 0x01), modifiers still reported, no out-of-bounds write. */
static void t_rollover(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);
    uint8_t keys[7] = {K_A, K_B, K_C, K_D, K_E, K_F, K_G};
    for (int i = 0; i < 7; i++) {
        kbd_state_press(&s, i, (i == 0) ? MOD_LSHIFT : 0, keys[i]);
    }
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    assert(r[0] == MOD_LSHIFT);   /* modifiers survive overflow */
    for (int j = 2; j < 8; j++) {
        assert(r[j] == 0x01);     /* ErrorRollOver in all keycode slots */
    }
}

/* The latch-at-press invariant: the (mod,key) recorded at the PRESS edge is what
 * stays asserted, even if the keymap (layer) would later resolve the same button
 * differently. main.c latches at press; release clears the SAME slot. We model a
 * layer change as: press with the L0 key, then (the button is still held) the app
 * does NOT re-press, so the report keeps the L0 key; a clean release clears it. */
static void t_latch_at_press_no_strand(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);
    kbd_state_press(&s, 1, 0, K_A);   /* pressed under layer 0 -> A */
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    assert(r[2] == K_A);
    /* layer changes mid-hold; main.c does not re-latch held buttons, so the report
     * is unchanged (A still held). The matching release clears exactly that key. */
    report_of(&s, r);
    assert(r[2] == K_A);
    kbd_state_release(&s, 1);
    report_of(&s, r);
    assert(r[2] == 0);
    assert(kbd_state_any_held(&s) == 0);
}

/* reset() drops every held key (the mode-flip / leave-Keyboard path) -> all-up. */
static void t_reset_clears_all(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);
    kbd_state_press(&s, 0, MOD_LCTRL, K_A);
    kbd_state_press(&s, 5, 0, K_B);
    assert(kbd_state_any_held(&s) == 1);
    kbd_state_reset(&s);
    assert(kbd_state_any_held(&s) == 0);
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    uint8_t zero[KBD_REPORT_LEN] = {0};
    assert(memcmp(r, zero, KBD_REPORT_LEN) == 0);
}

/* Out-of-range / null indices are ignored (defensive — no OOB write/read). */
static void t_bounds_safe(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);
    kbd_state_press(&s, -1, MOD_LSHIFT, K_A);
    kbd_state_press(&s, KBD_NUM_BUTTONS, 0, K_B);
    kbd_state_press(&s, 999, 0, K_C);
    assert(kbd_state_any_held(&s) == 0);
    kbd_state_release(&s, -1);
    kbd_state_release(&s, KBD_NUM_BUTTONS);
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    uint8_t zero[KBD_REPORT_LEN] = {0};
    assert(memcmp(r, zero, KBD_REPORT_LEN) == 0);
}

/* Releasing a button that was never pressed is harmless (the FWD/RWD mode-toggle
 * release that falls through to kbd_state_release in main.c). */
static void t_release_unpressed_is_noop(void)
{
    struct kbd_state s;
    kbd_state_reset(&s);
    kbd_state_press(&s, 1, 0, K_A);
    kbd_state_release(&s, 7);   /* idx 7 (FWD) was never pressed into the set */
    uint8_t r[KBD_REPORT_LEN];
    report_of(&s, r);
    assert(r[2] == K_A);        /* A unaffected, no stuck/dropped key */
}

static uint8_t events[32][8];
static int count, fail;

static int capture(enum mac_route route, const uint8_t *report)
{
    assert(route == MAC_BLE);
    if (fail) return 0;
    assert(count < 32);
    memcpy(events[count++], report, 8);
    return 1;
}

static void t_app_switch(void)
{
    for (unsigned profile = 0; profile < 8; ++profile) {
        struct app_switch app = {0};
        struct kbd_state k = {0};
        int mod = profile == 2 || profile == 3 ? 8 : 4;
        count = fail = 0;
        kbd_state_press(&k, 4, 0, 40);
        for (int tick = 0; tick < 100; tick++)
            app_switch_step(&app, &k, profile, MAC_BLE, 0, capture);
        assert(count == 2 && events[0][0] == mod && events[0][2] == 43);
        assert(events[1][0] == mod && events[1][2] == 0);
        kbd_state_release(&k, 4);
        app_switch_step(&app, &k, profile, MAC_BLE, 0, capture);
        assert(app.active && count == 2);
        for (int i = 5; i <= 8; i++) {
            kbd_state_press(&k, i, 0, 82);
            app_switch_step(&app, &k, profile, MAC_BLE, 0, capture);
            assert(events[count-1][0] == mod && events[count-1][2] == (i % 2 ? 79 : 80));
            if (i == 8) break;
            kbd_state_release(&k, i);
            app_switch_step(&app, &k, profile, MAC_BLE, 0, capture);
            assert(events[count-1][0] == mod && !events[count-1][2]);
        }
        kbd_state_press(&k, 4, 0, 40);
        app_switch_step(&app, &k, profile, MAC_BLE, 0, capture);
        assert(!events[count-1][0] && !events[count-1][2]);
        kbd_state_release(&k, 4);
        app_switch_step(&app, &k, profile, MAC_BLE, 0, capture);
        assert(!app.active && !events[count-1][0] && !events[count-1][2]);
    }
}

static void t_switch_faders(void)
{
    struct kbd_state k = {0};
    struct app_switch app = {0};
    struct kbd_faders f = {0};
    count = fail = 0;
    kbd_fader_sample(&f, &app, 0, 127);
    assert(!app.arrows.count);
    kbd_state_press(&k, 4, 0, 0);
    app_switch_step(&app, &k, 0, MAC_BLE, 0, capture);
    kbd_state_release(&k, 4);
    app_switch_step(&app, &k, 0, MAC_BLE, 0, capture);
    kbd_fader_sample(&f, &app, 1, 0);
    kbd_fader_sample(&f, &app, 0, 115);
    assert(!app.arrows.count);
    kbd_fader_sample(&f, &app, 0, 0);
    kbd_fader_sample(&f, &app, 1, 26);
    kbd_fader_sample(&f, &app, 1, 12);
    kbd_fader_sample(&f, &app, 0, 13);
    assert(app.arrows.count == 14);
    for (int i = 0; i < 14; ++i) {
        app_switch_step(&app, &k, 0, MAC_BLE, 0, capture);
        assert(events[count-1][0] == 4);
        assert(events[count-1][2] == (i >= 10 && i <= 12 ? 79 : 80));
        app_switch_step(&app, &k, 0, MAC_BLE, 0, capture);
        assert(events[count-1][0] == 4 && !events[count-1][2]);
    }
    assert(!app.arrows.count && !f.arrows.count);
}

static void t_plain_faders(void)
{
    struct app_switch app = {0};
    for (int p = 0; p < 8; ++p) {
        struct kbd_faders f = {.profile = p};
        uint8_t mods = 7;
        kbd_fader_sample(&f, &app, 0, 0);
        kbd_fader_sample(&f, &app, 1, 127);
        kbd_fader_sample(&f, &app, 0, 12);
        assert(!kbd_fader_next(&f, 24, &mods));
        kbd_fader_sample(&f, &app, 0, 127);
        kbd_fader_sample(&f, &app, 1, 0);
        kbd_fader_sample(&f, &app, 0, 114);
        kbd_fader_sample(&f, &app, 1, 13);
        assert(!app.arrows.count);
        for (int i = 0; i < 22; ++i) {
            int right = (i >= 10 && i < 20) || i == 21;
            assert(kbd_fader_next(&f, f.last_tap + 24, &mods) == (right ? 79 : 80));
            assert(!mods && !kbd_fader_next(&f, f.last_tap + 8, &mods));
        }
        assert(!kbd_fader_next(&f, f.last_tap + 24, &mods));
    }
}

static void t_level_faders(void)
{
    struct app_switch app = {0};
    uint8_t mods = 0;
    for (int p = 0; p < 8; ++p) {
        struct kbd_faders f = {.profile = p};
        int mac = p == 2 || p == 3;
        for (int idx = 2; idx <= 3; ++idx) {
            int steps = mac ? 16 : idx == 2 ? 20 : 50;
            int key = idx == 2 ? 58 : 65;
            kbd_fader_sample(&f, &app, idx, 0);
            kbd_fader_sample(&f, &app, idx, 1);
            assert(!kbd_fader_next(&f, 100, &mods));
            for (int up = 1; up >= 0; --up) {
                kbd_fader_sample(&f, &app, idx, up ? 127 : 0);
                for (int i = 0; i < steps; ++i) {
                    assert(kbd_fader_next(&f, f.last_tap + 24, &mods) == key + up);
                    assert(mods == 7);
                    assert(!kbd_fader_next(&f, f.last_tap + 8, &mods));
                }
                assert(!kbd_fader_next(&f, f.last_tap + 24, &mods));
            }
        }
    }
}

static void t_app_cancel(void)
{
    for (int scenario = 0; scenario < 4; ++scenario) {
        struct app_switch app = {0};
        struct kbd_state k = {0};
        count = fail = 0;
        kbd_state_press(&k, 4, 0, 0);
        app_switch_step(&app, &k, 1, MAC_BLE, scenario == 0, capture);
        fail = scenario == 3;
        app_switch_step(&app, &k, 1, scenario == 2 ? MAC_USB : MAC_BLE, 1, capture);
        fail = 0;
        app_switch_step(&app, &k, 1, MAC_BLE, 0, capture);
        kbd_state_release(&k, 4);
        app_switch_step(&app, &k, 1, MAC_BLE, 0, capture);
        assert(!app.active && count == (scenario ? 2 : 0));
        if (scenario) assert(!events[1][0] && !events[1][2]);
    }
}

static void t_mac_sessions(void)
{
    for (int layout = MAC_CHAT; layout <= MAC_DESKTOP; ++layout) {
        struct mac_keys m = {0};
        struct kbd_state k = {0};
        count = 0;
        kbd_state_press(&k, 3, 1, 43);
        mac_keys_step(&m, &k, layout, MAC_BLE, 0, 0, capture);
        mac_keys_step(&m, &k, layout, MAC_BLE, 8, 0, capture);
        assert(count == 2 && events[0][0] == 1);
        assert(events[0][2] == (layout == MAC_CLI ? 81 : 43));
        assert(events[1][0] == (layout == MAC_DESKTOP) && !events[1][2]);
        if (layout == MAC_DESKTOP) {
            for (int i = 5; i <= 8; ++i) {
                kbd_state_press(&k, i, 0, 82);
                mac_keys_step(&m, &k, layout, MAC_BLE, 30, 0, capture);
                assert(events[count-1][0] == (i % 2 ? 1 : 3) && events[count-1][2] == 43);
                mac_keys_step(&m, &k, layout, MAC_BLE, 38, 0, capture);
                assert(events[count-1][0] == 1 && events[count-1][2] == 0);
                if (i < 8) kbd_state_release(&k, i);
            }
        }
        kbd_state_release(&k, 3);
        mac_keys_step(&m, &k, layout, MAC_BLE, 300, 0, capture);
        assert(!events[count-1][0] && !events[count-1][2]);
        kbd_state_reset(&k);
        mac_keys_step(&m, &k, layout, MAC_BLE, 350, 0, capture);
        kbd_state_press(&k, 5, 0, 82);
        mac_keys_step(&m, &k, layout, MAC_BLE, 400, 0, capture);
        assert(events[count-1][2] == 82);
    }
}

static void t_mac_model(void)
{
    for (int scenario = 0; scenario < 6; ++scenario) {
        struct mac_keys m = {0};
        struct kbd_state k = {0};
        count = fail = 0;
        kbd_state_press(&k, 2, 8, 42);
        mac_keys_step(&m, &k, MAC_CHAT, MAC_BLE, 0, 0, capture);
        assert(!count);
        kbd_state_release(&k, 2);
        mac_keys_step(&m, &k, MAC_CHAT, MAC_BLE, scenario == 1 ? 100 : 700, 0, capture);
        for (int t = 708; t < 1700; t += 8) {
            fail = scenario == 2 && t == 796;
            mac_keys_step(&m, &k, MAC_CHAT, scenario == 3 && t == 796 ? MAC_USB : MAC_BLE,
                          t, scenario == 4 && t == 796, capture);
            if (scenario == 5 && t == 796) kbd_state_press(&k, 1, 0, 41);
        }
        assert(count >= 2 && !events[count-1][2] && !events[count-1][0]);
        if (scenario == 0) {
            const uint8_t command[] = {56,16,18,7,8,15,40};
            assert(count == 14);
            for (int i = 0; i < 7; ++i) {
                assert(events[2*i][2] == command[i] && !events[2*i][0]);
                assert(!events[2*i+1][2]);
            }
        } else if (scenario == 1) {
            assert(count == 2 && events[0][0] == 8 && events[0][2] == 42);
        } else {
            for (int i = 0; i < count; ++i) assert(events[i][2] != 40);
        }
    }
    fail = 0;
}

static void t_power_tap(void)
{
    struct kbd_tap t = {0};
    assert(!kbd_enter_step(&t, 0, 1, 1));
    assert(!kbd_enter_step(&t, 80, 0, 1));
    assert(!kbd_enter_step(&t, 110, 0, 1));
    assert(kbd_enter_step(&t, 130, 0, 1));
    assert(!kbd_enter_step(&t, 140, 0, 1));
    /* Combo released before Fn, a late rocker edge, and boot with Fn down. */
    for (int i = 0; i < 3; ++i) {
        assert(!kbd_enter_step(&t, 200, 1, i != 2));
        assert(!kbd_enter_step(&t, 250, 1, i != 0));
        assert(!kbd_enter_step(&t, 300, 0, 1));
        assert(!kbd_enter_step(&t, 320, 0, i != 1));
        assert(!kbd_enter_step(&t, 360, 0, 1));
    }
    assert(!kbd_enter_step(&t, 400, 1, 1));
    assert(!kbd_enter_step(&t, 900, 0, 1));
    assert(!kbd_enter_step(&t, 960, 0, 1));
    assert(!kbd_enter_step(&t, 980, 1, 1));
    assert(!kbd_enter_step(&t, 990, 0, 1));
    assert(!kbd_enter_step(&t, 1040, 0, 1));
}

int main(void)
{
    t_power_tap();
    t_app_switch();
    t_switch_faders();
    t_plain_faders();
    t_level_faders();
    t_app_cancel();
    t_mac_sessions();
    t_mac_model();
    t_hold_across_scans_then_release();
    t_two_held_keys();
    t_modifiers();
    t_duplicate_keys_collapse();
    t_rollover();
    t_latch_at_press_no_strand();
    t_reset_clears_all();
    t_bounds_safe();
    t_release_unpressed_is_noop();
    printf("all kbd_hid tests passed\n");
    return 0;
}
