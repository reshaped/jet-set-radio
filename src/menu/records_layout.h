#ifndef JGR_RECORDS_LAYOUT_H
#define JGR_RECORDS_LAYOUT_H

#include "motion/motion.h"

typedef struct {
    float x, y;
} RecordPoint;

typedef struct {
    float rank, units, value, name;
} TextScale;

typedef struct {
    char rank[5][7], format[3], dash[3];
#ifdef JGR_JP
    char fullwidth_dot[3];
#endif
    char dot[2], lap[9], p[3], t[3], s[3];
} ResultText;

/* the JP release adds a portrait for SKATER_POISON_JAM_ALT */
#ifdef JGR_JP
enum { RECORD_ICON_COUNT = 16 };
#else
enum { RECORD_ICON_COUNT = 15 };
#endif

/* result_ranks labels each row's place. result_icon_positions places each
 * row's portrait. result_colors colors each saved rank's name. result_icons
 * holds each saved skater ID's portrait */
extern ResultText result_text;
extern char *result_ranks[];
extern unsigned result_colors[6];
extern Model **result_icons[RECORD_ICON_COUNT];
extern RecordPoint result_icon_positions[];

/* each row's point on a records page, in screen pixels, and each column's
 * offset from that point. RECORD_STORY pages use the alternate_ tables,
 * with one offset and one scale for all five rows. a row's value is
 * right-aligned within ranking_value_widths */
extern const RecordPoint ranking_rows[5];
extern const RecordPoint alternate_rows[5];
extern const RecordPoint ranking_value_offsets[5];
extern const RecordPoint alternate_value_offset;
extern const RecordPoint ranking_units_offsets[5];
extern const RecordPoint alternate_units_offset;
extern const RecordPoint ranking_name_offsets[5];
extern const RecordPoint alternate_name_offset;
extern const int ranking_value_widths[5];
extern const TextScale ranking_text_scales[5];
extern const TextScale alternate_text_scale;

#define RECORD_SHADOW_COLOR 0xff000064
#define RECORD_SHADOW_DEPTH (-0.3F)

/* draw text at x and y. its shadow lies a pixel down and to the right, in
 * RECORD_SHADOW_COLOR at RECORD_SHADOW_DEPTH */
void draw_record_text(int x, int y, float depth, const char *text,
                      unsigned color, float scale);
/* draw character's portrait in row, where 0 is the top. character is a saved
 * skater ID below RECORD_ICON_COUNT, and row is below 5 */
void draw_record_icon(int character, int row);

#endif
