#include "bt_link_core.h"
#include "bt_gesture.h"
#include "bt_led.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t now;
static const uint8_t ready[] = {0x19, 0x82, 0xf0, 0, 0};
static const struct midi_msg note = {0x93, 60, 112, 3};

static void receive(struct bt_core *c, const uint8_t *bytes, size_t len)
{
    for (size_t i = 0; i < len; ++i) bt_receive(c, bytes[i], now++);
}

static void state(struct bt_core *c, uint8_t flags)
{
    const uint8_t event[] = {0x19, 0x81, 0xf0, 1, 0, flags};
    receive(c, event, sizeof event);
}

static void expect(struct bt_core *c, const uint8_t *frame, size_t size)
{
    const struct bt_frame *front = bt_front(c);
    assert(front && front->size == size && !memcmp(front->bytes, frame, size));
    bt_pop(c);
}

static void test_boot(void)
{
    struct bt_boot boot = {.phase = BT_RESET_HELD, .started = UINT32_MAX - 5};
    assert(bt_boot_step(&boot, 3, false) == BT_WAIT);
    assert(bt_boot_step(&boot, 40, false) == BT_RELEASE_RESET);
    assert(bt_boot_step(&boot, 49, true) == BT_WAIT);
    assert(bt_boot_step(&boot, 56, true) == BT_RELEASE_STRAP);
    struct bt_boot silent = boot;
    assert(bt_boot_step(&boot, 64, true) == BT_UP);
    assert(bt_boot_step(&boot, 3000, true) == BT_WAIT);
    assert(bt_boot_step(&silent, 600, false) == BT_PING);
    assert(bt_boot_step(&silent, 900, false) == BT_WAIT);
    assert(bt_boot_step(&silent, 1600, false) == BT_FAIL);
    assert(bt_boot_step(&silent, 1610, true) == BT_WAIT && silent.phase == BT_OFF);
}

static void test_frames(void)
{
    struct bt_core c = {0};
    const uint8_t ping[] = {0x19, 3, 0xf0, 0, 0};
    const uint8_t unknown[] = {0x19, 0x80, 0xf0, 5, 0, 0x19, 0x82, 0xf0, 0, 0};
    receive(&c, unknown, sizeof unknown);
    const uint8_t large[261] = {0x19, 0x80, 0xf0, 0, 1, 0x19, 0x82, 0xf0, 0, 0};
    receive(&c, large, sizeof large);
    assert(!c.ready && bt_queue_ping(&c));
    expect(&c, ping, sizeof ping);
    receive(&c, ready, 3);
    now += 100;
    receive(&c, ready, sizeof ready);
    assert(c.ready && !bt_queue_ping(&c));
    for (int i = 0; i < 3; ++i) {
        state(&c, i);
        assert(!bt_queue_midi(&c, &note));
    }
    state(&c, 3);
    const uint8_t report[8] = {0, 0, 4};
    assert(!bt_queue_hid(&c, report));
    assert(bt_queue_midi(&c, &note));
    receive(&c, ready, sizeof ready);
    assert(bt_midi_ready(&c));
    assert(bt_queue_midi(&c, &(struct midi_msg){0xc0, 5, 0, 2}));
    assert(bt_queue_midi(&c, &(struct midi_msg){0xf8, 0, 0, 1}));
    expect(&c, (uint8_t[]){0x19, 1, 0xf0, 3, 0, 0x93, 60, 112}, 8);
    expect(&c, (uint8_t[]){0x19, 1, 0xf0, 2, 0, 0xc0, 5}, 7);
    expect(&c, (uint8_t[]){0x19, 1, 0xf0, 1, 0, 0xf8}, 6);
    assert(bt_queue_midi(&c, &note));
    state(&c, 0);
    state(&c, 5);
    assert(!bt_front(&c) && !bt_midi_ready(&c));
    assert(bt_queue_hid(&c, report));
    expect(&c, (uint8_t[]){0x19, 2, 0xf0, 8, 0, 0, 0, 4, 0, 0, 0, 0, 0}, 13);
    state(&c, 7);
    assert(bt_queue_hid(&c, report) && bt_queue_midi(&c, &note));
    state(&c, 3);
    expect(&c, (uint8_t[]){0x19, 1, 0xf0, 3, 0, 0x93, 60, 112}, 8);
    assert(!bt_front(&c));
}

static void test_congestion(void)
{
    struct bt_core c = {0};
    receive(&c, ready, sizeof ready);
    state(&c, 3);
    const struct midi_msg cc = {0xb0, 7, 100, 3};
    state(&c, 7);
    for (unsigned i = 0; i < 40; ++i) assert(bt_queue_hid(&c, (uint8_t[8]){0}));
    assert(bt_queue_midi(&c, &cc));
    state(&c, 3);
    expect(&c, (uint8_t[]){0x19, 1, 0xf0, 3, 0, 0xb0, 7, 100}, 8);
    for (unsigned round = 0; round < 5; ++round) {
        for (unsigned i = 0; i < 100; ++i) assert(bt_queue_midi(&c, &cc));
        assert(c.count);
        for (int i = 0; i < 48; ++i)
            assert(bt_queue_midi(&c, &(struct midi_msg){0xb0, 123, 0, 3}));
        assert(bt_queue_midi(&c, &(struct midi_msg){0x80, 60, 0, 3}));
        assert(bt_queue_midi(&c, &(struct midi_msg){0xfc, 0, 0, 1}));
        assert(bt_queue_midi(&c, &(struct midi_msg){0xb0, 7, 0, 3}));
        while (c.count > 1) bt_pop(&c);
        expect(&c, (uint8_t[]){0x19, 1, 0xf0, 3, 0, 0xb0, 7, 0}, 8);
    }
}

static void test_toggle(void)
{
    bt_gesture_t g = {0};
    assert(!bt_gesture_step(&g, false, true));
    assert(!bt_gesture_step(&g, true, true));
    assert(!bt_gesture_step(&g, true, false));
    for (int i = 0; i < 1000; ++i)
        assert(!bt_gesture_step(&g, true, true) && g.active);
    assert(bt_gesture_step(&g, false, true));
    assert(!bt_gesture_step(&g, true, true));
    assert(!bt_gesture_step(&g, false, false));
    assert(!bt_gesture_step(&g, true, true));
    assert(bt_gesture_step(&g, true, false));
    assert(!bt_gesture_step(&g, false, false));
    assert(bt_led_mask(BT_LED_ON, 0) == bt_led_mask(BT_LED_OFF, BT_LED_TICKS - 1));
    assert(!bt_led_mask(BT_LED_CONNECTED, BT_LED_TICKS));
}

int main(void)
{
    test_boot();
    test_frames();
    test_congestion();
    test_toggle();
    puts("Bluetooth runtime tests passed");
    return 0;
}
