/*
 * RP2350 Test Application Linker Script for Boot3 Compatibility
 *
 * This linker script configures the application to work with the Boot3 bootloader.
 * Key features:
 * - Application starts at 0x10008000 (32KB offset from Boot3)
 * - Includes boot2 stage for proper RP2350 flash initialization
 * - Full pico-sdk compatibility with proper memory regions
 * - ARM Cortex-M33 vector table and memory layout
 *
 * Memory Layout:
 * - Boot3 occupies 0x10000000-0x10007FFF (32KB)
 * - This application occupies 0x10008000+ (4032KB available)
 * - RAM is standard RP2350 layout: 512KB main + 8KB scratch
 */

/*
 * RP2350 Memory Configuration
 * These regions match the RP2350 hardware specifications
 */
MEMORY
{
    /* Flash memory - application area only (Boot3 uses first 32KB) */
    FLASH(rx) : ORIGIN = 0x10008000, LENGTH = 4032k

    /* Main system RAM - 512KB */
    RAM(rwx)  : ORIGIN = 0x20000000, LENGTH = 512k

    /* Scratch RAM regions for stack and other uses */
    SCRATCH_X(rwx) : ORIGIN = 0x20040000, LENGTH = 4k
    SCRATCH_Y(rwx) : ORIGIN = 0x20041000, LENGTH = 4k
}

/*
 * Entry point for the application
 * This symbol is referenced by the ARM Cortex-M33 reset handler
 */
ENTRY(_entry_point)

/*
 * Section definitions for RP2350 application
 * This layout is compatible with pico-sdk and Boot3 handoff
 */
SECTIONS
{
    /* Flash binary start marker */
    .flash_begin : {
        __flash_binary_start = .;
    } > FLASH

    /*
     * Boot Stage 2 (boot2) - Required for RP2350
     * This 256-byte bootloader stage initializes flash and jumps to application
     * Even though we're loaded by Boot3, we still need boot2 for proper initialization
     */
    .boot2 : {
        __boot2_start__ = .;
        KEEP (*(.boot2))
        __boot2_end__ = .;
    } > FLASH

    /* Verify boot2 is exactly 256 bytes as required by RP2350 */
    ASSERT(__boot2_end__ - __boot2_start__ == 256,
        "ERROR: Pico second stage bootloader must be 256 bytes in size")

    /*
     * Main application code and data
     * The boot2 stage will jump to the start of .text after initialization
     */
    .text : {
        __logical_binary_start = .;

        /* ARM Cortex-M33 vector table - must be first */
        KEEP (*(.vectors))

        /* Pico SDK binary info header */
        KEEP (*(.binary_info_header))
        __binary_info_header_end = .;

        /* Reset and startup code */
        KEEP (*(.reset))

        /* Main application code */
        *(.text*)
        . = ALIGN(4);

        /* Read-only data */
        *(.rodata*)
        . = ALIGN(4);

        /* Flash data (constants, strings, etc.) */
        *(SORT_BY_ALIGNMENT(SORT_BY_NAME(.flashdata*)))
        . = ALIGN(4);
    } > FLASH

    /* ARM exception handling tables */
    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > FLASH

    __exidx_start = .;
    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > FLASH
    __exidx_end = .;

    /*
     * Pico SDK binary information
     * Contains metadata about the application for debugging and identification
     */
    . = ALIGN(4);
    __binary_info_start = .;
    .binary_info :
    {
        KEEP(*(.binary_info.keep.*))
        *(.binary_info.*)
    } > FLASH
    __binary_info_end = .;
    . = ALIGN(4);

    /* End of flash code sections */
    __etext = .;

    /*
     * RAM-based vector table (optional)
     * Can be used for interrupt vector relocation at runtime
     */
    .ram_vector_table (COPY): {
        *(.ram_vector_table)
    } > RAM

    /*
     * Initialized data section
     * Contains global variables with initial values
     */
    .data : {
        __data_start__ = .;
        *(vtable)

        /* Time-critical code that needs to run from RAM */
        *(.time_critical*)

        /* All other initialized data */
        *(.data*)

        . = ALIGN(4);
        __data_end__ = .;
    } > RAM AT> FLASH

    /*
     * Uninitialized data that should not be zeroed
     * Used by pico-sdk for specific purposes
     */
    .uninitialized_data (COPY): {
        . = ALIGN(4);
        __uninitialized_data_start__ = .;
        *(.uninitialized_data*)
        . = ALIGN(4);
        __uninitialized_data_end__ = .;
    } > RAM

    /* Load address for initialized data copying */
    __data_load_start__ = LOADADDR(.data);

    /*
     * Zero-initialized data section (BSS)
     * Contains global variables that start as zero
     */
    .bss  : {
        . = ALIGN(4);
        __bss_start__ = .;
        *(SORT_BY_ALIGNMENT(SORT_BY_NAME(.bss*)))
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > RAM

    /*
     * Heap section for dynamic memory allocation
     * Grows upward from end of BSS toward stack
     */
    .heap (COPY):
    {
        __end__ = .;
        end = __end__;
        KEEP(*(.heap*))
        __HeapLimit = .;
    } > RAM

    /*
     * Stack sections for dual-core RP2350
     * Each core gets its own stack in scratch RAM
     */

    /* Core 1 stack (if used) */
    .stack1_dummy (COPY):
    {
        *(.stack1*)
    } > SCRATCH_X

    /* Core 0 stack (main application) */
    .stack_dummy (COPY):
    {
        KEEP(*(.stack*))
    } > SCRATCH_Y

    /* Flash end marker */
    .flash_end : {
        PROVIDE(__flash_binary_end = .);
    } > FLASH

    /*
     * Stack and memory limit definitions
     * These are used by the runtime system for memory management
     */
    __StackLimit = ORIGIN(RAM) + LENGTH(RAM);

    __StackOneTop = ORIGIN(SCRATCH_X) + LENGTH(SCRATCH_X);
    __StackTop = ORIGIN(SCRATCH_Y) + LENGTH(SCRATCH_Y);
    __StackOneBottom = __StackOneTop - SIZEOF(.stack1_dummy);
    __StackBottom = __StackTop - SIZEOF(.stack_dummy);
    PROVIDE(__stack = __StackTop);

    /*
     * Memory usage validation
     * Ensure we don't exceed available memory
     */
    ASSERT(__StackLimit >= __HeapLimit, "region RAM overflowed")

    /*
     * Binary info header validation
     * Must be in first 256 bytes for pico-sdk compatibility
     */
    ASSERT(__binary_info_header_end - __logical_binary_start <= 256,
           "Binary info must be in first 256 bytes of the binary")
}