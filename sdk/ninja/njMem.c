#include <ninja.h>
#include <sg_xpt.h>

/* each copy below stores an element as the controlling expression of a
 * switch with no case. in C, the switch adds nothing to the store. this
 * spelling of the loop builds the original's code */
void njMemCopy4(void *dst, const void *src, Sint32 num)
{
    do {
        switch (*(Uint32 *)dst = *(const Uint32 *)src) {
        }
        src = (const Uint32 *)src + 1;
        dst = (Uint32 *)dst + 1;
    } while (--num != 0);
}

/* njMemCopy2 starts on a four-byte boundary, as in the image */
/* clang-format off */
#pragma asm
        .ALIGN      4
#pragma endasm
    /* clang-format on */

    void njMemCopy2(void *dst, const void *src, Sint32 num)
{
    do {
        switch (*(Sint16 *)dst = *(const Sint16 *)src) {
        }
        src = (const Sint16 *)src + 1;
        dst = (Sint16 *)dst + 1;
    } while (--num != 0);
}

/* njMemCopy starts on a four-byte boundary, as in the image */
/* clang-format off */
#pragma asm
        .ALIGN      4
#pragma endasm
    /* clang-format on */

    void njMemCopy(void *dst, const void *src, Sint32 num)
{
    do {
        switch (*(Sint8 *)dst = *(const Sint8 *)src) {
        }
        src = (const Sint8 *)src + 1;
        dst = (Sint8 *)dst + 1;
    } while (--num != 0);
}
