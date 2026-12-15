#include "stages/grind_square/scroll.h"
#include "stages/place56.h"

#ifdef JGR_JP
/* De La reads the UV animations from the stage archive. the other releases
 * link scroll.c's */
#define SCROLL_DATA(id, offset)                                                \
    ((UvAnimation *)(STAGE_BUFFER_ADDRESS + (offset)))
#else
#define SCROLL_DATA(id, offset) (&stage6_scroll_##id)
#endif

#define MOTION(id, offset)                                                     \
    case id:                                                                   \
        p->data.motion = STAGE_MOTION(STAGE6_OFFSET(offset));                  \
        p->flags |= PLACEMENT_MOTION;                                          \
        break
#define SCROLL(id, offset)                                                     \
    case id:                                                                   \
        p->data.scroll = SCROLL_DATA(id, offset);                              \
        p->flags |= PLACEMENT_UV;                                              \
        break

void init_stage6_objects(Task *task)
{
    int cell;
    TaskPlacement *p;

    for (cell = 0; cell < STAGE6_CELL_COUNT; ++cell) {
        p = stage6_group3_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                switch (p->index) {
                    MOTION(GRIND_SQUARE_PLATFORM, 0x17e208);
                    SCROLL(0, 0x2418);
                    SCROLL(1, 0x24b0);
                    SCROLL(2, 0x2548);
                    SCROLL(3, 0x25e0);
                    SCROLL(4, 0x2678);
                    SCROLL(5, 0x2710);
                    SCROLL(6, 0x27a8);
                    SCROLL(7, 0x2840);
                    SCROLL(8, 0x28d8);
                    SCROLL(9, 0x2970);
                    SCROLL(12, 0x22e8);
                    SCROLL(13, 0x2380);
                    MOTION(14, 0x18f400);
                    MOTION(15, 0x192118);
                    MOTION(16, 0x195ae0);
                    SCROLL(17, 0x4988);
                    MOTION(18, 0x195c80);
                    SCROLL(19, 0x69a0);
                    MOTION(20, 0x19f278);
                    MOTION(21, 0x1a2250);
                    MOTION(22, 0x1a22b8);
                    MOTION(23, 0x1d7060);
                    MOTION(24, 0x1e5ee8);
                /* unlike the other SCROLL entries, this sets PLACEMENT_MOTION,
                 * not PLACEMENT_UV. the UV prop it spawns reads neither */
                case GRIND_SQUARE_UV_WITH_MOTION_FLAG:
                    p->data.scroll = SCROLL_DATA(25, 0x6a38);
                    p->flags |= PLACEMENT_MOTION;
                    break;
                    MOTION(26, 0x1e5f60);
                    MOTION(27, 0x1f5f08);
                    MOTION(28, 0x1f5fb0);
                    MOTION(29, 0x1f75a8);
                    MOTION(30, 0x1f7b30);
                    MOTION(31, 0x1f8528);
                    SCROLL(32, 0x8a50);
                    MOTION(33, 0x1f85f8);
                    SCROLL(34, 0x8ae8);
                }
                ++p;
            }
        }
    }
}
