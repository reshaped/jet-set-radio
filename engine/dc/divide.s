! wrappers for libgcc's SH-4 division helpers. the link wraps them, so a call
! to __sdivsi3_i4i or __udivsi3_i4i comes here. a __real_ name reaches the
! helper itself. each divides R4 by R5 and returns the quotient in R0
!
! the helpers' table lookup can fault on an unaligned read for a divisor of 0.
! a wrapper returns 0 for it instead. x % 0 is then x, where GCC computes the
! remainder as x - x / y * y. any other divisor jumps to libgcc's helper,
! which returns to the caller
!
! GCC keeps registers live across these calls that a C function could
! clobber. so a wrapper uses only R0, R1 and T

    .section .text.__wrap___sdivsi3_i4i, "ax", %progbits
    .globl ___wrap___sdivsi3_i4i
    .type ___wrap___sdivsi3_i4i, @function
    .align 2
___wrap___sdivsi3_i4i:
    tst       r5, r5
    bt        1f
    mov.l     2f, r1
    jmp       @r1
    nop
1:  rts
    mov       #0, r0
    .align 2
2:  .long     ___real___sdivsi3_i4i
    .size ___wrap___sdivsi3_i4i, . - ___wrap___sdivsi3_i4i

    .section .text.__wrap___udivsi3_i4i, "ax", %progbits
    .globl ___wrap___udivsi3_i4i
    .type ___wrap___udivsi3_i4i, @function
    .align 2
___wrap___udivsi3_i4i:
    tst       r5, r5
    bt        1f
    mov.l     2f, r1
    jmp       @r1
    nop
1:  rts
    mov       #0, r0
    .align 2
2:  .long     ___real___udivsi3_i4i
    .size ___wrap___udivsi3_i4i, . - ___wrap___udivsi3_i4i
