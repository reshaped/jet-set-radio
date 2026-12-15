#include "timing.h"
#include "draw/matrix.h"
#include "draw/screen.h"
#include "menu/records_menu.h"
#include "menu/menu_render.h"
#include "save/models.h"

/* the list shows ROWS_SHOWN districts' headings and the CELLS_SHOWN cells of
 * their pages. its top row runs from 0 to LAST_TOP_ROW */
#define ROWS_SHOWN 3
#define CELLS_SHOWN 12
#define LAST_TOP_ROW 2

static inline void draw_record_frame(RecordsMenu *menu, int row)
{
    animate_loop(result_frame, result_frame_motions, menu->frame);
    if (menu->selection == STORY_PAGE(DISTRICT_SHIBUYA) ||
        menu->selection == STORY_PAGE(DISTRICT_KOGANE)) {
        animate_raised(result_labels_short, result_label_motions, menu->frame,
                       row);
    } else {
        animate_raised(result_labels_full, result_label_motions, menu->frame,
                       row);
    }
}

#define TOP_ROW(offset) (*(int *)((char *)result_top_rows + (offset)))

/* both arrows wrap their frame at the up motion's length. the down motion
 * must be at least as long */
static inline void draw_record_arrows(RecordsMenu *menu, unsigned offset)
{
    if (TOP_ROW(offset) > 0) {
        Motion *up = result_arrow_up_motion;
        draw_motion(result_arrow_up, up, (int)menu->frame % up->frames,
                    MESH_EASY);
    }
    if (TOP_ROW(offset) < LAST_TOP_ROW) {
        draw_motion(result_arrow_down, result_arrow_down_motion,
                    (int)menu->frame % result_arrow_up_motion->frames,
                    MESH_EASY);
    }
}

#ifdef __MWERKS__
#include "task/stack.h"
#include "system/member_offset.h"

/* RANGE_REGISTERS calls animate_range without its last argument, count.
 * DRAW_FIRST and draw_scrolled_cells push count themselves, since the image
 * pushes it before it loads the other arguments */
typedef int (*RangeRegisters)(Model ***, Motion ***, float, int, int);
#define RANGE_REGISTERS ((RangeRegisters)animate_range)
#define DRAW_FIRST(objects, motions, frame, selected, count)                   \
    do {                                                                       \
        push_int_argument(count);                                              \
        RANGE_REGISTERS(objects, motions, frame, selected, 0);                 \
        pop_argument();                                                        \
    } while (0)
#else
#define DRAW_FIRST(objects, motions, frame, selected, count)                   \
    animate_range(objects, motions, frame, selected, 0, count)
#endif

static inline void draw_scrolled_cells(RecordsMenu *menu,
                                       register unsigned offset)
{
#ifdef __MWERKS__
    enum { frame_offset = MEMBER_OFFSET(RecordsMenu, frame) };
    register int top_row, selected;
    register unsigned displacement;
    register int *selection;

    push_int_argument(CELLS_SHOWN);
    /* clang-format off */
    asm {
        MOV.L result_top_rows, R0
        MOV.L frame_offset, R2
        MOV R2, displacement
    }
    /* clang-format on */
    selection = &menu->selection;
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L @(R0, offset), top_row
        .set reorder
    }
    asm {
        .set noreorder
        MOV.L @selection, selected
        .set reorder
    }
    /* clang-format on */
    RANGE_REGISTERS(result_cells, result_cell_motions,
                    *(float *)((char *)menu + displacement), selected,
                    top_row << 2);
    pop_argument();
#else
    animate_range(result_cells, result_cell_motions, menu->frame,
                  menu->selection, TOP_ROW(offset) << 2, CELLS_SHOWN);
#endif
}

void draw_records_menu(RecordsMenu *menu)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];
    int row;
    unsigned offset;

    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    translate(menu->position.x, menu->position.y, menu->position.z);
    scale_matrix(menu->scale, menu->scale, menu->scale);
    switch (menu->state) {
    case RECORDS_START:
    case RECORDS_INTRO:
        if (animate_once(result_intro, result_intro_motions, menu->frame) ==
            1) {
            menu->state = RECORDS_SELECT;
        }
        break;
    case RECORDS_SELECT:
        row = menu->selection >> 2;
        draw_record_frame(menu, row);
        if (ALL_RECORDS) {
            njPushMatrixEx();
            translate(0, menu->scroll, 0);
            offset = row << 2;
            animate_range(result_headings, result_heading_motions, menu->frame,
                          row, TOP_ROW(offset), ROWS_SHOWN);
            draw_scrolled_cells(menu, offset);
            njPopMatrixEx();
            draw_record_arrows(menu, offset);
        } else {
            DRAW_FIRST(result_headings, result_heading_motions, menu->frame,
                       row, ROWS_SHOWN);
            DRAW_FIRST(result_cells, result_cell_motions, menu->frame,
                       menu->selection, CELLS_SHOWN);
        }
        draw_record_scores(menu);
        break;
    case RECORDS_UP:
    case RECORDS_DOWN:
        row = menu->selection >> 2;
        draw_record_frame(menu, row);
        njPushMatrixEx();
        translate(0, menu->scroll, 0);
        animate_raised(result_headings, result_heading_motions, menu->frame,
                       row);
        animate_raised(result_cells, result_cell_motions, menu->frame,
                       menu->selection);
        njPopMatrixEx();
        row <<= 2;
        draw_record_arrows(menu, row);
        draw_record_scores(menu);
        break;
    case RECORDS_EXIT:
        break;
    }
    menu->frame += MOTION_STEP;
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
}
