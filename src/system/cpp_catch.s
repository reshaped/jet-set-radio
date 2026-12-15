; the rest of cpp_unwind.c's new_nothrow_handler, from its catch action's type
; pointer on. the section is byte-aligned, so the pointer sits at the odd
; address right after the action's kind byte. an operand written n*2 is
; cpp_unwind.h's SMALL(n)
        .section .exception,1,1,2
        .extern _bad_alloc_name

        .equ LAST, 128
        .equ ACTIVE_CATCH, 13
        .equ SPECIFICATION, 15

        .long _bad_alloc_name
        .byte 38*2,24*2
        .byte LAST+SPECIFICATION,0,70*2,0
        .byte LAST+ACTIVE_CATCH,0
        .end
