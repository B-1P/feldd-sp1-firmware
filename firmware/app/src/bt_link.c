#include "bt_link.h"
#include "bt_link_core.h"
#include <hal/nrf_gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>

#define RESET_N NRF_GPIO_PIN_MAP(0, 10)
#define STRAP   NRF_GPIO_PIN_MAP(1, 1)

static const struct device *const uart = DEVICE_DT_GET(DT_NODELABEL(uart0));
static struct bt_core link;
static bool initialized;
static struct bt_boot boot;

/* nrfx FIFO copies a complete frame to EasyDMA before returning. */
BUILD_ASSERT(CONFIG_UART_0_NRF_TX_BUFFER_SIZE >= sizeof(link.queue[0].bytes));
BUILD_ASSERT(DT_PROP(DT_NODELABEL(uart0), hw_flow_control));

static void service(const struct device *dev, void *arg)
{
    ARG_UNUSED(arg);
    if (!uart_irq_update(dev)) return;
    unsigned key = irq_lock();
    uint8_t b;
    while (uart_fifo_read(dev, &b, 1) == 1) {
        if (boot.phase >= BT_STRAP_HELD) bt_receive(&link, b, k_uptime_get_32());
    }
    if (uart_irq_tx_ready(dev)) {
        const struct bt_frame *frame = bt_front(&link);
        if (!frame) {
            uart_irq_tx_disable(dev);
        } else if (uart_fifo_fill(dev, frame->bytes, frame->size) == frame->size) {
            bt_pop(&link);
        }
    }
    irq_unlock(key);
}

void bt_link_suspend(void)
{
    /* Preload the output latches before enabling drive. Also safe before UART
     * setup, e.g. when the charge-only gate goes directly to SYSTEM_OFF. */
    nrf_gpio_pin_clear(RESET_N);
    nrf_gpio_cfg_output(RESET_N);
    nrf_gpio_pin_set(STRAP);
    nrf_gpio_cfg_output(STRAP);
}

void bt_link_init(void)
{
    bt_link_suspend();
    initialized = device_is_ready(uart) && uart_irq_callback_user_data_set(uart, service, NULL) == 0;
}

bool bt_link_bt_is_on(void)
{
    return boot.phase != BT_OFF;
}

void bt_link_bt_off(void)
{
    unsigned key = irq_lock();
    boot.phase = BT_OFF;
    if (initialized) {
        uart_irq_tx_disable(uart);
        uart_irq_rx_disable(uart);
    }
    link.ready = false;
    link.flags = link.count = link.used = link.pending_count = 0;
    bt_link_suspend();
    irq_unlock(key);
}

void bt_link_bt_on(void)
{
    bt_link_bt_off();
    /* Discard stale UART bytes during the reset hold. */
    boot = (struct bt_boot){.phase = BT_RESET_HELD, .started = k_uptime_get_32()};
    if (initialized) uart_irq_rx_enable(uart);
}

int bt_link_poll(void)
{
    if (boot.phase == BT_OFF || boot.phase == BT_ONLINE) return 0;
    unsigned key = irq_lock();
    int event = 0;
    switch (initialized ? bt_boot_step(&boot, k_uptime_get_32(), link.ready) : BT_FAIL) {
    case BT_RELEASE_RESET:
        nrf_gpio_pin_set(RESET_N);
        break;
    case BT_RELEASE_STRAP:
        nrf_gpio_pin_clear(STRAP);
        break;
    case BT_PING:
        if (bt_queue_ping(&link)) uart_irq_tx_enable(uart);
        break;
    case BT_UP:
        event = 1;
        break;
    case BT_FAIL:
        bt_link_bt_off();
        event = -1;
        break;
    case BT_WAIT:
        break;
    }
    irq_unlock(key);
    return event;
}

bool bt_link_midi_ready(void)
{
    unsigned key = irq_lock();
    bool ready = boot.phase == BT_ONLINE && bt_midi_ready(&link);
    irq_unlock(key);
    return ready;
}

void bt_link_send_midi(const struct midi_msg *m)
{
    unsigned key = irq_lock();
    if (boot.phase == BT_ONLINE && bt_queue_midi(&link, m)) uart_irq_tx_enable(uart);
    irq_unlock(key);
}

#ifdef CONFIG_FELDD_BT_LINK_HID
bool bt_link_tap_key(uint8_t modifiers, uint8_t usage)
{
    unsigned key = irq_lock();
    bool sent = boot.phase == BT_ONLINE && link.count <= BT_QUEUE_SIZE - 2 &&
        bt_queue_hid(&link, (uint8_t[8]){modifiers, 0, usage});
    if (sent) {
        bt_queue_hid(&link, (uint8_t[8]){0});
        uart_irq_tx_enable(uart);
    }
    irq_unlock(key);
    return sent;
}

bool bt_link_hid_ready(void)
{
    unsigned key = irq_lock();
    bool ready = boot.phase == BT_ONLINE && bt_hid_ready(&link);
    irq_unlock(key);
    return ready;
}

bool bt_link_send_hid(const uint8_t report[8])
{
    unsigned key = irq_lock();
    bool sent = boot.phase == BT_ONLINE && bt_queue_hid(&link, report);
    if (sent) uart_irq_tx_enable(uart);
    irq_unlock(key);
    return sent;
}
#endif
