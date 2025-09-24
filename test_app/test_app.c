/*
 * RP2350 Test Application for Boot3 Compatibility Testing
 *
 * This application is designed to test the Boot3→Application handoff sequence.
 * It provides clear visual and debug feedback to determine if the handoff is working.
 *
 * Memory Layout:
 * - Application is linked to start at 0x10008000 (32KB offset from Boot3)
 * - Uses standard pico-sdk initialization and libraries
 * - Includes proper boot2 stage for RP2350 flash setup
 *
 * Expected Behavior After Boot3 Handoff:
 * 1. 20 fast LED blinks (50ms on/off) - startup indication
 * 2. USB CDC enumeration with debug messages
 * 3. Slow heartbeat pattern (1 second on/off) - main loop indication
 *
 * If you see these patterns, the Boot3 handoff is working correctly.
 * If the LED never blinks after BOOT command, the handoff is failing.
 */

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include <stdio.h>

/* Application configuration */
#define LED_PIN 25              /* Built-in LED pin on RP2350 dev board */
#define STARTUP_BLINKS 20       /* Number of fast blinks on startup */
#define STARTUP_BLINK_MS 50     /* Startup blink timing (fast) */
#define HEARTBEAT_MS 1000       /* Heartbeat timing (slow) */

/**
 * Application entry point
 * This function is called after Boot3 completes the handoff sequence
 */
int main() {
    /*
     * Pico SDK Initialization
     * This includes USB CDC setup for debug output
     * If handoff worked, we should see USB re-enumerate
     */
    stdio_init_all();

    /* Initialize LED GPIO */
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    /*
     * Startup Debug Output
     * If USB CDC is working, these messages should appear
     */
    printf("\n=== RP2350 Test Application Started ===\n");
    printf("This message indicates Boot3 handoff was successful!\n");
    printf("LED Pin: %d\n", LED_PIN);
    printf("Starting LED startup sequence...\n");

    /*
     * Startup LED Sequence: 20 Fast Blinks
     * This provides immediate visual confirmation that the application started
     * Different from Boot3's 3-blink pattern to clearly distinguish
     */
    for (int i = 0; i < STARTUP_BLINKS; i++) {
        gpio_put(LED_PIN, 1);
        sleep_ms(STARTUP_BLINK_MS);
        gpio_put(LED_PIN, 0);
        sleep_ms(STARTUP_BLINK_MS);

        /* Progress indicators every 5 blinks */
        if ((i + 1) % 5 == 0) {
            printf("Startup blink progress: %d/%d\n", i + 1, STARTUP_BLINKS);
        }
    }

    printf("Startup sequence complete! Beginning heartbeat pattern...\n");
    printf("If you see this message and the LED patterns, Boot3 handoff is working!\n");

    /* Brief pause between startup and heartbeat patterns */
    sleep_ms(1000);

    /*
     * Main Application Loop: Heartbeat Pattern
     * Slow, steady blinking indicates the application is running normally
     * This continues indefinitely to show ongoing operation
     */
    int heartbeat_count = 0;
    while (true) {
        /* LED ON phase */
        gpio_put(LED_PIN, 1);
        printf("Heartbeat %d: LED ON\n", ++heartbeat_count);
        sleep_ms(HEARTBEAT_MS);

        /* LED OFF phase */
        gpio_put(LED_PIN, 0);
        printf("Heartbeat %d: LED OFF\n", heartbeat_count);
        sleep_ms(HEARTBEAT_MS);

        /*
         * Periodic status messages
         * Every 10 heartbeats, confirm the application is still running
         */
        if (heartbeat_count % 10 == 0) {
            printf("Application running normally - %d heartbeats completed\n",
                   heartbeat_count);
        }
    }

    /*
     * This return should never be reached due to the infinite loop above
     * If we somehow get here, it indicates an unexpected condition
     */
    return 0;
}