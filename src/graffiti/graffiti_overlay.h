#ifndef JGR_GRAFFITI_OVERLAY_H
#define JGR_GRAFFITI_OVERLAY_H

#include "draw/rectangle.h"

typedef struct {
    unsigned values[4];
} OverlayColors;
typedef struct {
    SpritePoint values[4];
} OverlayPoints;

/* two lines of description for each built-in design, in unlock flag order */
extern const char *(*graffiti_descriptions)[2];
/* the waiting overlay and the failed one each read their own copy of the
 * same quad */
extern OverlayColors graffiti_dim_colors, graffiti_alt_dim_colors;
extern OverlayPoints graffiti_dim_points, graffiti_alt_dim_points;
/* the format of the tolerance level in every language but Japanese */
extern char graffiti_number_format[];

#endif
