#include "textures/interface.h"
#include "draw/matrix.h"
#include "menu/records_layout.h"
#include "save/models.h"
#include "draw/texture_buffer.h"

void draw_record_icon(int character, int row)
{
    float scale = 0.91F;
    njPushMatrix(0);
    njSetTexture(&sysoption_02_set_000);
    translate(result_icon_positions[row].x, result_icon_positions[row].y, 0);
    scale_matrix(scale, scale, scale);
    njCnkEasyDrawObject(*result_icons[character]);
    njPopMatrix(1);
}
