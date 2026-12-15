#include "task/task.h"
#include "menu/records_layout.h"
#include "text/text.h"

void destroy_records_menu(Task *task)
{
}

void draw_record_text(int x, int y, float depth, const char *text,
                      unsigned color, float scale)
{
    draw_scaled_color_text(x, y, depth, text, color, scale);
    draw_scaled_color_text(x + 1, y + 1, RECORD_SHADOW_DEPTH, text,
                           RECORD_SHADOW_COLOR, scale);
}
