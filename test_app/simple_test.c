/*
 * Simple RP2350 Test Application for Boot3 - Correct Version
 * Linked for 0x10008000 to work with Boot3 bootloader
 */

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include <stdio.h>

#define LED_PIN 25

int main() {
    // Initialize pico-sdk
    stdio_init_all();

    // Initialize LED
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    printf("\n=== RP2350 Test Application Started ===\n");
    printf("Boot3 handoff successful!\n");

    // 20 fast blinks to show application started
    for (int i = 0; i < 20; i++) {
        gpio_put(LED_PIN, 1);
        sleep_ms(50);
        gpio_put(LED_PIN, 0);
        sleep_ms(50);

        if ((i + 1) % 5 == 0) {
            printf("Startup blink: %d/20\n", i + 1);
        }
    }

    printf("Application running - starting heartbeat\n");

    // Heartbeat pattern
    int count = 0;
    while (true) {
        gpio_put(LED_PIN, 1);
        printf("Heartbeat %d: ON\n", ++count);
        sleep_ms(1000);

        gpio_put(LED_PIN, 0);
        printf("Heartbeat %d: OFF\n", count);
        sleep_ms(1000);
    }

    return 0;
}