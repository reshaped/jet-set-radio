OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_START_SYS)

PHDRS {
    code PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x8c010000;
    /* Shinobi scans for the handle between the two marker strings. */
    .entry : {
        KEEP(*(ENTRY))
        KEEP(*(DSGLH))
        KEEP(*(.data.ovg_libhdl))
        KEEP(*(DSGLE))
    } :code
    ASSERT(SIZEOF(.entry) == 0x80, "unexpected Shinobi header")

    .text ALIGN(32) : { *(.text .text.* P PSG) } :code
    .rodata ALIGN(32) : { *(.rodata .rodata.*) } :code

    /* The GD loader has already placed the initialized data in RAM.
       Give both of strt1.src's copy loops an empty range. */
    .data ALIGN(32) : {
        _data_start = .;
        _sdk_data_start = .;
        KEEP(*(C CSG))
        *(.data .data.*)
        . = ALIGN(32);
        _data32_start = .;
        _sdk_data32_start = .;
        _ram_start = .;
        _ram_end = .;
        _sdk_ram_start = .;
        _sdk_ram_end = .;
    } :data

    /* Clear BSS in the word loop. The final table entry
       doubles as the lower bound of the heap in sbInitSystem. */
    .bss (NOLOAD) : {
        _bss_start = .;
        *(.bss .bss.* B COMMON)
        . = ALIGN(32);
        _bss_end = .;
        _bss32_start = .;
        _bss32_end = .;
        _sdk_bss_start = .;
        _sdk_bss_end = .;
        _sdk_bss32_start = .;
        _sdk_bss32_end = .;
    } :data
    ASSERT((__nj_unit_matrix_ & 7) == 0 && (__nj_view_matrix_ & 7) == 0,
           "Ninja paired matrix transfers require 8-byte alignment")
    ASSERT(_sdk_bss32_end < 0x8c800000, "static storage overlaps the asset buffers")
    /DISCARD/ : { *(NOP_PAD .comment .note* .eh_frame*) }
}
