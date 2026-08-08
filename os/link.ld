/* Линкер-скрипт для плоского бинаря Xandr в ОС Foxiwium.
   Точка входа на 0x400000 (загрузчик ядра грузит одну страницу). */

ENTRY(_start)

SECTIONS {
    . = 0x400000;

    .text : ALIGN(16) {
        KEEP(*(.text._start))
        *(.text.startup.*)
        *(.text*)
    }

    .rodata : ALIGN(16) {
        *(.rodata*)
        *(.rdata*)
    }

    .data : ALIGN(16) {
        *(.data*)
    }

    .bss : ALIGN(16) {
        *(.bss*)
        *(COMMON)
    }

    /DISCARD/ : {
        *(.note.gnu.property)
        *(.note*)
        *(.comment*)
        *(.eh_frame*)
        *(.symtab)
        *(.strtab)
        *(.shstrtab)
    }
}
