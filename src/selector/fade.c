#include "selector.h"
#include "draw/rectangle.h"

int advance_selector_fade(void)
{
    fade_opacity += fade_speed;
    if (fade_speed > 0.0F) {
        if (fade_opacity >= 1.0F) {
            fade_opacity = 1.0F;
            return 1;
        }
    } else if (fade_speed < 0.0F) {
        if (fade_opacity <= 0.0F) {
            fade_opacity = 0.0F;
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}

/* the fade's quad, in screen pixels from the top left corner */
#define FADE_WIDTH 640.0F
#define FADE_HEIGHT 512.0F
/* a packed color's alpha byte: its top 8 bits, 255 when opaque */
#define OPAQUE_ALPHA 255.0F
#define ALPHA_SHIFT 24

void draw_selector_fade(void)
{
    SpritePoint corners[] = {{0.0F, 0.0F},
                             {FADE_WIDTH, 0.0F},
                             {FADE_WIDTH, FADE_HEIGHT},
                             {0.0F, FADE_HEIGHT}};
    unsigned colors[4];
    Polygon2D polygon = {0, 0, 0, 4};

    polygon.points = corners;
    polygon.colors = colors;
    colors[0] = colors[1] = colors[2] = colors[3] =
        (unsigned)(int)(fade_opacity * OPAQUE_ALPHA) << ALPHA_SHIFT;
    njDrawPolygon2D(&polygon, 4, -1.0F, NJD_FILL | NJD_TRANSPARENT);
}
