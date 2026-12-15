#include "menu/logo.h"

#define WHITE {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}
/* x 64 and y -16 center the 512-pixel page on the 640 by 480 screen */
#define PAGE(id)                                                               \
    static Sprite page_##id = {id,   0x2580, 64,    -16, 512, 512, 0, 0,       \
                               0.5F, 0.5F,   WHITE, 0,   0,   1,   1};         \
    static SpriteList list_##id = {                                            \
        &page_##id, 1, 0, 0, -1, 0, 1, 1, {1, 1, 1, 1, 0, 0, 0, 0}}

PAGE(0);
PAGE(1);
PAGE(2);
PAGE(3);

LogoPageSet logo_pages = {{&list_0, &list_1, &list_2, &list_3}};
