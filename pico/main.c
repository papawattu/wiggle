// Mouse wiggler for the Pico 1 and 2, with or without Wi-Fi: a USB HID mouse that occasionally moves a few
// pixels and straight back, so the pointer ends up where it started.
// Same behaviour as wiggler.py; settings are build options in CMakeLists.txt.
#include "pico/rand.h"
#include "pico/stdlib.h"
#include "tusb.h"

#ifdef CYW43_WL_GPIO_LED_PIN
#include "pico/cyw43_arch.h"
#endif

#define STEP_DELAY_MS   15    // between 1px steps: looks like natural motion
#define SEND_TIMEOUT_MS 1000  // give up on a wiggle if the host stops polling
#define RETRY_DELAY_MS  5000  // laptop asleep, unplugged or not enumerated yet

_Static_assert(WIGGLE_MIN_INTERVAL >= 1, "WIGGLE_MIN_INTERVAL must be at least 1");
_Static_assert(WIGGLE_MAX_INTERVAL >= WIGGLE_MIN_INTERVAL,
               "WIGGLE_MAX_INTERVAL must not be less than WIGGLE_MIN_INTERVAL");
_Static_assert(WIGGLE_MAX_INTERVAL <= 86400, "WIGGLE_MAX_INTERVAL must be at most a day");
_Static_assert(WIGGLE_DISTANCE >= 1, "WIGGLE_DISTANCE must be at least 1");

// Matches the report descriptor
typedef struct __attribute__((packed)) {
    uint8_t buttons;
    int8_t x, y, wheel;
} mouse_report_t;

static const int8_t directions[8][2] = {
    {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1},
};

#ifdef CYW43_WL_GPIO_LED_PIN
// Wi-Fi boards: the LED is wired to the wireless chip
static bool have_led;

static void init_led(void) {
    have_led = cyw43_arch_init() == 0;  // if it fails, carry on without the LED
}

static void set_led(bool on) {
    if (have_led) cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
}
#else
static void init_led(void) {
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
}

static void set_led(bool on) {
    gpio_put(PICO_DEFAULT_LED_PIN, on);
}
#endif

// Keep USB serviced while waiting
static void wait_ms(uint32_t ms) {
    absolute_time_t end = make_timeout_time_ms(ms);
    while (!time_reached(end)) {
        tud_task();
        best_effort_wfe_or_timeout(make_timeout_time_ms(1));
    }
}

static bool send(int8_t dx, int8_t dy) {
    mouse_report_t report = {.x = dx, .y = dy};
    absolute_time_t deadline = make_timeout_time_ms(SEND_TIMEOUT_MS);
    // Never request remote wakeup: a sleeping laptop stays asleep
    while (tud_mounted() && !tud_suspended() && !time_reached(deadline)) {
        if (tud_hid_ready()) return tud_hid_report(0, &report, sizeof(report));
        tud_task();
    }
    return false;
}

static bool wiggle(void) {
    const int8_t *dir = directions[get_rand_32() % 8];
    for (int i = 0; i < 2 * WIGGLE_DISTANCE; i++) {
        int sign = i < WIGGLE_DISTANCE ? 1 : -1;
        if (!send((int8_t)(sign * dir[0]), (int8_t)(sign * dir[1]))) return false;
        if (i == 0) set_led(true);
        wait_ms(STEP_DELAY_MS);
    }
    return true;
}

int main(void) {
    // Before USB, as it blocks while loading wireless firmware on Wi-Fi boards
    init_led();
    tusb_init();

    while (true) {
        bool ok = wiggle();
        set_led(false);
        if (ok) {
            uint32_t range_ms = (WIGGLE_MAX_INTERVAL - WIGGLE_MIN_INTERVAL) * 1000u;
            wait_ms(WIGGLE_MIN_INTERVAL * 1000u + get_rand_32() % (range_ms + 1));
        } else {
            wait_ms(RETRY_DELAY_MS);
        }
    }
}

// Required by TinyUSB; the mouse has no reports to read or write on request
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t type,
                               uint8_t *buffer, uint16_t len) {
    (void)instance; (void)report_id; (void)type; (void)buffer; (void)len;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t type,
                           const uint8_t *buffer, uint16_t len) {
    (void)instance; (void)report_id; (void)type; (void)buffer; (void)len;
}
