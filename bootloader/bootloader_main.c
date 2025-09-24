/*
 * RP2350 Boot Stage 3 Main Implementation
 *
 * This bootloader acts as Boot Stage 3, executing after the pico-sdk Boot Stage 2.
 * It provides USB CDC communication for firmware management and application handoff.
 *
 * Memory Layout:
 * - 0x10000000-0x10007FFF: Boot Stage 3 (this bootloader, ~30KB)
 * - 0x10008000-0x103FFFFF: Application space (4032KB available)
 *
 * Key Features:
 * - USB CDC interface for commands and debugging
 * - Application validation (vector table analysis)
 * - Safe handoff to validated applications
 * - Interactive command processing
 * - LED status indicators
 *
 * Commands Available:
 * - INFO: Show bootloader information
 * - VALIDATE: Validate loaded application
 * - BOOT: Attempt to boot application
 * - PING: Test communication
 * - LED_ON/LED_OFF: Control status LED
 * - RESET: Restart bootloader
 */

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/flash.h"
#include "hardware/watchdog.h"
#include "tusb.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* Version information */
#define BOOT3_VERSION "1.0.0"

/* Memory layout constants for RP2350 */
#define APPLICATION_START   0x10008000  /* Application starts at 32KB offset */
#define APPLICATION_SIZE    0x3F8000    /* ~4MB - 32KB available for application */
#define LED_PIN            25           /* Built-in LED pin */
#define BOOT_PIN           10           /* Boot mode selection pin (active low) */

/**
 * Safe CDC printf for bootloader communication
 * Only transmits if USB CDC is connected to avoid blocking
 *
 * @param format Printf-style format string
 * @param ... Variable arguments for formatting
 */
void cdc_printf(const char* format, ...) {
    if (tud_cdc_connected()) {
        char buffer[256];
        va_list args;
        va_start(args, format);
        int len = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);

        /* Send data and flush immediately for real-time communication */
        tud_cdc_write(buffer, len);
        tud_cdc_write_flush();
    }
}

/* Bootloader state variables */
static bool application_valid = false;      /* True if application passes validation */
static bool force_boot3_mode = false;      /* True if should stay in bootloader mode */

/**
 * Validate application in flash memory
 * Performs comprehensive checks on the ARM Cortex-M33 vector table
 *
 * @return true if application is valid and safe to boot
 */
static bool validate_application(void) {
    volatile uint32_t* app_vector = (volatile uint32_t*)APPLICATION_START;

    /*
     * ARM Cortex-M33 Vector Table Validation
     * The first two entries are critical:
     * [0] = Initial Stack Pointer (must point to valid RAM)
     * [1] = Reset Vector (must point to valid code with Thumb bit set)
     */

    /* Check stack pointer - must be in RP2350 RAM range */
    uint32_t stack_ptr = app_vector[0];
    if (stack_ptr < 0x20000000 || stack_ptr > 0x20082000) {
        cdc_printf("Boot3: Invalid stack pointer 0x%08lX (not in RAM)\n",
                   (unsigned long)stack_ptr);
        return false;
    }

    /* Check reset vector - must be in application space with Thumb bit */
    uint32_t reset_vector = app_vector[1];
    if (reset_vector < APPLICATION_START ||
        reset_vector >= (APPLICATION_START + APPLICATION_SIZE) ||
        !(reset_vector & 1)) {  /* ARM Thumb mode requires LSB = 1 */
        cdc_printf("Boot3: Invalid reset vector 0x%08lX\n",
                   (unsigned long)reset_vector);
        return false;
    }

    /* Check for erased flash (common when no application is loaded) */
    if (stack_ptr == 0x00000000 || stack_ptr == 0xFFFFFFFF ||
        reset_vector == 0x00000000 || reset_vector == 0xFFFFFFFF) {
        cdc_printf("Boot3: Application appears erased\n");
        return false;
    }

    cdc_printf("Boot3: Application valid (SP: 0x%08lX, Reset: 0x%08lX)\n",
               (unsigned long)stack_ptr, (unsigned long)reset_vector);
    return true;
}

/**
 * Boot decision logic
 * Determines whether to stay in bootloader mode or boot the application
 *
 * @return true if should stay in bootloader mode
 */
static bool check_boot_decision(void) {
    /* Check hardware boot pin (GPIO 10, active low with pull-up) */
    gpio_init(BOOT_PIN);
    gpio_set_dir(BOOT_PIN, GPIO_IN);
    gpio_pull_up(BOOT_PIN);

    /* Small delay to allow pull-up to stabilize */
    sleep_ms(10);

    bool boot_pin_active = !gpio_get(BOOT_PIN);
    if (boot_pin_active) {
        cdc_printf("Boot3: Boot pin active - staying in bootloader\n");
        return true;  /* Force bootloader mode */
    }

    /* Validate the application */
    application_valid = validate_application();
    if (!application_valid) {
        cdc_printf("Boot3: Invalid application - staying in bootloader\n");
        return true;  /* Stay in bootloader if app is invalid */
    }

    /* Application is valid - will auto-boot after delay */
    cdc_printf("Boot3: Application ready - will boot in 2 seconds\n");
    return false;  /* Will boot application */
}

/**
 * Application handoff sequence
 * Transfers control from Boot3 to the validated application
 *
 * This is the critical sequence that we're debugging. The bootloader
 * successfully reaches this point, validates the application, and
 * executes the handoff, but the application never starts running.
 */
static void boot_application(void) {
    if (!application_valid) {
        cdc_printf("Boot3: Cannot boot invalid application\n");
        return;
    }

    /* Read application vector table */
    volatile uint32_t* app_vector = (volatile uint32_t*)APPLICATION_START;
    uint32_t app_stack = app_vector[0];  /* Initial stack pointer */
    uint32_t app_entry = app_vector[1];  /* Reset handler address */

    cdc_printf("Boot3: ARM handoff to 0x%08lX (SP: 0x%08lX)\n",
               (unsigned long)app_entry, (unsigned long)app_stack);

    /* Allow debug message to be transmitted */
    sleep_ms(100);

    /*
     * Clean USB disconnect to prevent host-side issues
     * This ensures the application can re-enumerate USB if needed
     */
    tud_disconnect();
    sleep_ms(50);

    /*
     * ARM Cortex-M33 Handoff Sequence
     * This follows ARM recommendations for bootloader handoff
     */

    /* Disable all interrupts during handoff */
    __asm volatile ("cpsid i" : : : "memory");

    /* Set Vector Table Offset Register to application location */
    volatile uint32_t* vtor = (volatile uint32_t*)0xE000ED08;
    *vtor = APPLICATION_START;

    /* Set Main Stack Pointer to application's initial stack */
    __asm volatile ("MSR msp, %0" : : "r" (app_stack) : "memory");

    /* Memory barriers to ensure all changes are committed */
    __asm volatile ("dsb" : : : "memory");  /* Data Synchronization Barrier */
    __asm volatile ("isb" : : : "memory");  /* Instruction Synchronization Barrier */

    /*
     * Jump to application reset handler
     * Clear Thumb bit (LSB) before jumping as function pointer
     */
    void (*reset_handler)(void) = (void (*)(void))(app_entry & ~1U);
    reset_handler();

    /* Should never reach here if handoff was successful */
    while(1) {
        /* If we get here, the application failed to start */
        gpio_put(LED_PIN, 1);
        sleep_ms(100);
        gpio_put(LED_PIN, 0);
        sleep_ms(100);
    }
}

/**
 * USB CDC command processing
 * Handles interactive commands from the host computer
 *
 * @param cmd Null-terminated command string
 */
static void process_command(const char* cmd) {
    if (strncmp(cmd, "INFO", 4) == 0) {
        /* Display bootloader information */
        cdc_printf("Boot3: RP2350 Boot Stage 3 v" BOOT3_VERSION "\n");
        cdc_printf("Memory: Boot2->Boot3->App (0x10000000->0x10000100->0x10008000)\n");
        cdc_printf("Application: %s\n", application_valid ? "VALID" : "INVALID");

    } else if (strncmp(cmd, "VALIDATE", 8) == 0) {
        /* Re-validate the application */
        application_valid = validate_application();
        cdc_printf("%s\n", application_valid ? "APP_VALID" : "APP_INVALID");

    } else if (strncmp(cmd, "BOOT", 4) == 0) {
        /* Attempt to boot the application */
        cdc_printf("BOOT_ATTEMPTING\n");
        boot_application();

    } else if (strncmp(cmd, "PING", 4) == 0) {
        /* Test communication */
        cdc_printf("PONG_BOOT3\n");

    } else if (strncmp(cmd, "LED_ON", 6) == 0) {
        /* Turn on status LED */
        gpio_put(LED_PIN, 1);
        cdc_printf("LED_ON\n");

    } else if (strncmp(cmd, "LED_OFF", 7) == 0) {
        /* Turn off status LED */
        gpio_put(LED_PIN, 0);
        cdc_printf("LED_OFF\n");

    } else if (strncmp(cmd, "RESET", 5) == 0) {
        /* Restart the bootloader */
        cdc_printf("RESET_BOOT3\n");
        sleep_ms(100);
        watchdog_enable(1, 1);  /* 1ms watchdog timeout */
        while(1);  /* Wait for watchdog reset */

    } else {
        /* Unknown command */
        cdc_printf("UNKNOWN_COMMAND\n");
    }
}

/**
 * Main bootloader entry point
 * Initializes hardware, checks boot conditions, and runs main loop
 */
int main(void) {
    /*
     * Hardware Initialization
     * Note: stdio_init_all() is commented out to avoid conflicts with manual TinyUSB setup
     */
    tusb_init();

    /* Initialize status LED */
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    /*
     * Boot3 startup sequence - 3 fast blinks to indicate bootloader start
     * This differentiates from application LED patterns
     */
    for (int i = 0; i < 3; i++) {
        gpio_put(LED_PIN, 1);
        sleep_ms(100);
        gpio_put(LED_PIN, 0);
        sleep_ms(100);
    }

    cdc_printf("\nBoot3: RP2350 Boot Stage 3 starting\n");

    /* Determine boot mode based on hardware and software conditions */
    force_boot3_mode = check_boot_decision();

    /*
     * Auto-boot logic: If application is valid and no override conditions,
     * automatically boot after a 2-second delay to allow user intervention
     */
    if (!force_boot3_mode && application_valid) {
        sleep_ms(2000);  /* 2-second delay for user intervention */
        boot_application();
    }

    /* Enter interactive bootloader mode */
    cdc_printf("Boot3: Interactive mode - commands: INFO, VALIDATE, BOOT, PING, LED_ON/OFF, RESET\n");

    /*
     * Main bootloader loop
     * Handles USB communication and LED status indication
     */
    bool usb_connected = false;
    uint32_t blink_counter = 0;

    while (true) {
        /* Process USB events */
        tud_task();

        /*
         * USB connection state management
         * Provides visual feedback via LED and debug messages
         */
        if (tud_cdc_connected() && !usb_connected) {
            usb_connected = true;
            gpio_put(LED_PIN, 1);  /* Solid LED when connected */
            cdc_printf("Boot3: USB connected\n");
        } else if (!tud_cdc_connected() && usb_connected) {
            usb_connected = false;
            cdc_printf("Boot3: USB disconnected\n");
        }

        /*
         * Command processing
         * Read and process commands from USB CDC interface
         */
        if (tud_cdc_connected() && tud_cdc_available()) {
            char buffer[64];
            uint32_t count = tud_cdc_read(buffer, sizeof(buffer) - 1);
            if (count > 0) {
                buffer[count] = '\0';

                /* Remove line endings */
                char* newline = strchr(buffer, '\r');
                if (newline) *newline = '\0';
                newline = strchr(buffer, '\n');
                if (newline) *newline = '\0';

                /* Process non-empty commands */
                if (strlen(buffer) > 0) {
                    process_command(buffer);
                }
            }
        }

        /*
         * LED blink pattern when not connected
         * Slow blink indicates bootloader is running but not connected
         */
        if (!usb_connected) {
            blink_counter++;
            if (blink_counter > 500000) {  /* Adjust timing as needed */
                gpio_put(LED_PIN, !gpio_get(LED_PIN));
                blink_counter = 0;
            }
        }
    }

    return 0;  /* Should never reach here */
}