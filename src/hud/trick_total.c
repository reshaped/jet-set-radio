#include "hud/trick_display.h"
#include "hud/digits.h"

void destroy_area_message(Task *task)
{
    (void)task;
}

void clear_trick_points(void)
{
    trick_point_total[0] = 0;
}

void add_trick_points(int points)
{
    trick_point_total[0] += points;
}

int get_trick_points(void)
{
    return trick_point_total[0];
}

void draw_trick_total(float x, float y, float z, int value, float scale,
                      int style)
{
    draw_aligned_digits(x, y, z, value, scale, style);
}
