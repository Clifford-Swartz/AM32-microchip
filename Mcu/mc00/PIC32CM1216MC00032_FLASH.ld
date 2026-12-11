/*
 * GCC linker script for AM32 on Microchip PIC32CM1216MC00032
 *
 * Flash Map (128 KB Main Flash + 4 KB dedicated Data Flash / RWWEE):
 *   0x00000000 - 0x00000FFF : 4 KB AM32 single-wire bootloader
 *   0x00001000 - 0x000010FF : Application vector table (VTOR = 0x00001000)
 *   0x00001100 - 0x0000110F : .firmware_info (16 bytes)
 *   0x00001110 - 0x0001FFDF : Application code & rodata (~123.7 KB)
 *   0x0001FFE0 - 0x0001FFFF : .file_name (32 bytes)
 *   0x00400000 - 0x00400FFF : 4 KB Data Flash (RWWEE) for AM32 EEPROM buffer
 *   0x20000000 - 0x20003FFF : 16 KB SRAM
 */

OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(Reset_Handler)

MEMORY
{
    boot          (rx)  : ORIGIN = 0x00000000, LENGTH = 0x00001000
    flash_vectab  (rx)  : ORIGIN = 0x00001000, LENGTH = 0x00000100
    flash_version (rx)  : ORIGIN = 0x00001100, LENGTH = 0x00000010
    rom           (rx)  : ORIGIN = 0x00001110, LENGTH = 0x0001E6D0
    file_name     (rx)  : ORIGIN = 0x0001F7E0, LENGTH = 0x00000020
    eeprom_flash  (rx)  : ORIGIN = 0x0001F800, LENGTH = 0x00000800
    dataflash     (rx)  : ORIGIN = 0x00400000, LENGTH = 0x00001000
    ram           (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00004000
}

STACK_SIZE = DEFINED(STACK_SIZE) ? STACK_SIZE : 0x0800;
HEAP_SIZE  = DEFINED(HEAP_SIZE)  ? HEAP_SIZE  : 0x0100;

SECTIONS
{
    .vectors :
    {
        . = ALIGN(4);
        _sfixed = .;
        KEEP(*(.vectors .vectors.*))
        . = ALIGN(4);
    } > flash_vectab

    .firmware_version :
    {
        . = ALIGN(4);
        KEEP(*(.firmware_info))
        . = ALIGN(4);
    } > flash_version

    .text :
    {
        . = ALIGN(4);
        *(.text .text.* .gnu.linkonce.t.*)
        *(.glue_7t) *(.glue_7)
        *(.rodata .rodata* .gnu.linkonce.r.*)
        *(.ARM.extab* .gnu.linkonce.armextab.*)

        . = ALIGN(4);
        KEEP(*(.init))
        . = ALIGN(4);
        __preinit_array_start = .;
        KEEP(*(.preinit_array))
        __preinit_array_end = .;

        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;

        . = ALIGN(4);
        KEEP(*(.fini))
        . = ALIGN(4);
        __fini_array_start = .;
        KEEP(*(.fini_array))
        KEEP(*(SORT(.fini_array.*)))
        __fini_array_end = .;

        . = ALIGN(4);
        _efixed = .;
    } > rom

    PROVIDE_HIDDEN(__exidx_start = .);
    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > rom
    PROVIDE_HIDDEN(__exidx_end = .);

    . = ALIGN(4);
    _etext = .;

    .file_name :
    {
        . = ALIGN(4);
        KEEP(*(.file_name))
        . = ALIGN(4);
    } > file_name

    .relocate : AT(_etext)
    {
        . = ALIGN(4);
        _srelocate = .;
        *(.ramfunc .ramfunc.*)
        *(.data .data.*)
        . = ALIGN(4);
        _erelocate = .;
    } > ram

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        _szero = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        _ezero = .;
    } > ram

    .heap (NOLOAD) :
    {
        . = ALIGN(8);
        _sheap = .;
        . = . + HEAP_SIZE;
        . = ALIGN(8);
        _eheap = .;
    } > ram

    .stack (NOLOAD) :
    {
        . = ALIGN(8);
        _sstack = .;
        . = . + STACK_SIZE;
        . = ALIGN(8);
        _estack = .;
    } > ram

    . = ALIGN(4);
    _end = .;
    _ram_end_ = ORIGIN(ram) + LENGTH(ram) - 1;
}
