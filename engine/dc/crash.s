! syIntInit copies the words from _crash_vector through _crash_vector_last to
! the general exception and TLB miss vectors, VBR + 0x100 and VBR + 0x400.
! R15 moves to the vector's own stack before the first store, since the old
! stack may be what failed. the SH-4 keeps the old R15 in SGR
    .section .bss.crash_stack, "aw", @nobits
    .align 5
    .space 4096
.Lstack_top:

    .section .text.crash_vector, "ax", @progbits
    .align 2
    .globl _crash_vector
    .globl _crash_vector_last
_crash_vector:
    mov.l   .Lstack, r15
! push the registers in syIntMasterISR's order, which crash.c reads as a
! Frame
    stc.l   ssr, @-r15
    stc.l   spc, @-r15
    sts.l   pr, @-r15
    stc.l   gbr, @-r15
    stc.l   vbr, @-r15
    sts.l   mach, @-r15
    sts.l   macl, @-r15
    mov.l   r14, @-r15
    mov.l   r13, @-r15
    mov.l   r12, @-r15
    mov.l   r11, @-r15
    mov.l   r10, @-r15
    mov.l   r9, @-r15
    mov.l   r8, @-r15
    mov.l   r7, @-r15
    mov.l   r6, @-r15
    mov.l   r5, @-r15
    mov.l   r4, @-r15
    mov.l   r3, @-r15
    mov.l   r2, @-r15
    mov.l   r1, @-r15
    mov.l   r0, @-r15
    stc.l   sr, @-r15
! clear SR.FD, so FPUL and FPSCR can be stored. SR.BL stays set, and blocks
! interrupts
    stc     sr, r0
    mov.l   .Lfpu, r1
    and     r1, r0
    ldc     r0, sr
    sts.l   fpul, @-r15
    sts.l   fpscr, @-r15
! FPSCR 0x40000 for crash_exception: single precision, round to nearest,
! denormals as zero
    mov     #4, r0
    shll16  r0
    lds     r0, fpscr
    mov.l   .Lhandler, r0
    jmp     @r0
    mov     r15, r4
    .align 2
.Lstack: .long .Lstack_top
.Lfpu:   .long 0xffff7fff
_crash_vector_last:
.Lhandler:
    .long   _crash_exception
