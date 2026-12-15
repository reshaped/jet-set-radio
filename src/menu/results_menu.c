#pragma aligndata8(choice_frame)
#include "menu/records_menu.h"
#include "archives/buffers.h"
#include "save/models.h"
#include "motion/motion.h"
#include "menu/records_layout.h"

/* the options archive's data loads at option_buffer. MODEL_SLOT and
 * MOTION_SLOT address its pointer slots */
#define MODEL_SLOT(offset) ((Model **)(option_buffer + (offset)))
#define MOTION_SLOT(offset) ((Motion **)(option_buffer + (offset)))

/* the menu frame's two halves, drawn still. choice_frame draws them for the
 * settings tab */
Model **result_frame[] = {&menu_left, &menu_right, 0};
Motion **result_frame_motions[3] = {0};

Model **result_intro[] = {
    MODEL_SLOT(0x074), MODEL_SLOT(0x080), MODEL_SLOT(0x08c),
    MODEL_SLOT(0x0a8), MODEL_SLOT(0x104), MODEL_SLOT(0x0d0),
    MODEL_SLOT(0x16c), MODEL_SLOT(0x138), MODEL_SLOT(0x0f8),
    MODEL_SLOT(0x0c4), MODEL_SLOT(0x160), MODEL_SLOT(0x12c),
    MODEL_SLOT(0x0ec), MODEL_SLOT(0x0b8), MODEL_SLOT(0x154),
    MODEL_SLOT(0x120), MODEL_SLOT(0x188), 0,
};
Motion **result_intro_motions[] = {
    MOTION_SLOT(0x078), MOTION_SLOT(0x084), MOTION_SLOT(0x090),
    MOTION_SLOT(0x0ac), MOTION_SLOT(0x108), MOTION_SLOT(0x0d4),
    MOTION_SLOT(0x170), MOTION_SLOT(0x13c), MOTION_SLOT(0x0fc),
    MOTION_SLOT(0x0c8), MOTION_SLOT(0x164), MOTION_SLOT(0x130),
    MOTION_SLOT(0x0f0), MOTION_SLOT(0x0bc), MOTION_SLOT(0x158),
    MOTION_SLOT(0x124), MOTION_SLOT(0x18c), 0,
};

Model **result_headings[] = {
    MODEL_SLOT(0x074), MODEL_SLOT(0x080), MODEL_SLOT(0x08c),
    MODEL_SLOT(0x098), MODEL_SLOT(0x0a0), 0,
};
Motion **result_heading_motions[] = {
    MOTION_SLOT(0x07c), MOTION_SLOT(0x088), MOTION_SLOT(0x094),
    MOTION_SLOT(0x09c), MOTION_SLOT(0x0a4), 0,
};

Model **result_labels_short[] = {MODEL_SLOT(0x0a8), MODEL_SLOT(0x190),
                                 MODEL_SLOT(0x188), 0};
Model **result_labels_full[] = {
    MODEL_SLOT(0x0a8),
    MODEL_SLOT(0x0b0),
    MODEL_SLOT(0x190),
    MODEL_SLOT(0x188),
    0,
};
Motion **result_label_motions[5] = {0};

/* a cell per records page, in selection order */
Model **result_cells[] = {
    MODEL_SLOT(0x104), MODEL_SLOT(0x0d0), MODEL_SLOT(0x16c),
    MODEL_SLOT(0x138), MODEL_SLOT(0x0f8), MODEL_SLOT(0x0c4),
    MODEL_SLOT(0x160), MODEL_SLOT(0x12c), MODEL_SLOT(0x0ec),
    MODEL_SLOT(0x0b8), MODEL_SLOT(0x154), MODEL_SLOT(0x120),
    MODEL_SLOT(0x110), MODEL_SLOT(0x0dc), MODEL_SLOT(0x178),
    MODEL_SLOT(0x144), MODEL_SLOT(0x118), MODEL_SLOT(0x0e4),
    MODEL_SLOT(0x180), MODEL_SLOT(0x14c), 0,
};
Motion **result_cell_motions[] = {
    MOTION_SLOT(0x10c), MOTION_SLOT(0x0d8), MOTION_SLOT(0x174),
    MOTION_SLOT(0x140), MOTION_SLOT(0x100), MOTION_SLOT(0x0cc),
    MOTION_SLOT(0x168), MOTION_SLOT(0x134), MOTION_SLOT(0x0f4),
    MOTION_SLOT(0x0c0), MOTION_SLOT(0x15c), MOTION_SLOT(0x128),
    MOTION_SLOT(0x114), MOTION_SLOT(0x0e0), MOTION_SLOT(0x17c),
    MOTION_SLOT(0x148), MOTION_SLOT(0x11c), MOTION_SLOT(0x0e8),
    MOTION_SLOT(0x184), MOTION_SLOT(0x150), 0,
};

/* a portrait per saved skater ID. unlike the lists above, this one has no
 * null slot at its end */
Model **result_icons[] = {
    MODEL_SLOT(0x234), MODEL_SLOT(0x238), MODEL_SLOT(0x23c), MODEL_SLOT(0x240),
    MODEL_SLOT(0x244), MODEL_SLOT(0x248), MODEL_SLOT(0x24c), MODEL_SLOT(0x250),
    MODEL_SLOT(0x254), MODEL_SLOT(0x258), MODEL_SLOT(0x25c), MODEL_SLOT(0x260),
    MODEL_SLOT(0x264), MODEL_SLOT(0x268), MODEL_SLOT(0x26c),
#ifdef JGR_JP
    MODEL_SLOT(0x270),
#endif
};

float result_scroll_positions[] = {0, 0, 11.6F, 23.2F, 23.2F};
int result_top_rows[] = {0, 0, 1, 2, 2};

char *result_ranks[] = {
    result_text.rank[0], result_text.rank[1], result_text.rank[2],
    result_text.rank[3], result_text.rank[4],
};
unsigned result_colors[] = {
    0xff0096d2, 0xff3ca028, 0xffa0dc1e, 0xffffc800, 0xffff8200, 0xffff5a00,
};

RecordPoint result_icon_positions[] = {
    {-2.3F, 0.85F},  {-2.3F, -5.0F},  {-2.3F, -10.6F},
    {-2.3F, -16.3F}, {-2.3F, -21.9F},
};

/* the records text is fullwidth Shift JIS apart from dot and the %s
 * formats. the places read 1ST to 5TH, but the US and EU releases write 2nd
 * in lowercase */
ResultText result_text = {
    {
        "\x82\x50\x82\x72\x82\x73",
#ifdef JGR_JP
        "\x82\x51\x82\x6d\x82\x63",
#else
        "\x82\x51\x82\x8e\x82\x84",
#endif
        "\x82\x52\x82\x71\x82\x63",
        "\x82\x53\x82\x73\x82\x67",
        "\x82\x54\x82\x73\x82\x67",
    },
    "%s",
    "\x81\x5b",
#ifdef JGR_JP
    "\x81\x44",
#endif
    ".",
    "\x82\x6b\x82\x60\x82\x6f%s",
    "\x82\x90",
    "\x82\x94",
    "\x82\x93",
};

/* the settings tab's models. choice_ac and choice_ca hold the two sound
 * choices in either order, each with its own motions. choice_bd and
 * choice_db hold the two vibration choices the same way. the current
 * setting picks the order */
Model **choice_frame[] = {&menu_left, &menu_right, 0};
Motion **choice_frame_motions[3] = {0};

Model **choice_intro[] = {MODEL_SLOT(0x014), MODEL_SLOT(0x05c),
                          MODEL_SLOT(0x068), 0};
Motion **choice_intro_motions[] = {MOTION_SLOT(0x018), MOTION_SLOT(0x060),
                                   MOTION_SLOT(0x06c), 0};
Model **choice_intro_a[] = {MODEL_SLOT(0x01c), 0};
Motion **choice_intro_motion_a[] = {MOTION_SLOT(0x020), 0};
Model **choice_intro_b[] = {MODEL_SLOT(0x04c), 0};
Motion **choice_intro_motion_b[] = {MOTION_SLOT(0x050), 0};
Model **choice_intro_c[] = {MODEL_SLOT(0x02c), 0};
Motion **choice_intro_motion_c[] = {MOTION_SLOT(0x030), 0};
Model **choice_intro_d[] = {MODEL_SLOT(0x03c), 0};
Motion **choice_intro_motion_d[] = {MOTION_SLOT(0x040), 0};

Model **choice_headings[] = {MODEL_SLOT(0x068), MODEL_SLOT(0x05c),
                             MODEL_SLOT(0x014), 0};
Motion **choice_heading_motions[] = {MOTION_SLOT(0x070), MOTION_SLOT(0x064),
                                     MOTION_SLOT(0x018), 0};
Model **choice_ac[] = {MODEL_SLOT(0x01c), MODEL_SLOT(0x02c), 0};
Motion **choice_ac_motions[] = {MOTION_SLOT(0x024), MOTION_SLOT(0x038), 0};
Model **choice_ca[] = {MODEL_SLOT(0x02c), MODEL_SLOT(0x01c), 0};
Motion **choice_ca_motions[] = {MOTION_SLOT(0x034), MOTION_SLOT(0x028), 0};
Model **choice_bd[] = {MODEL_SLOT(0x04c), MODEL_SLOT(0x03c), 0};
Motion **choice_bd_motions[] = {MOTION_SLOT(0x054), MOTION_SLOT(0x048), 0};
Model **choice_db[] = {MODEL_SLOT(0x03c), MODEL_SLOT(0x04c), 0};
Motion **choice_db_motions[] = {MOTION_SLOT(0x044), MOTION_SLOT(0x058), 0};
