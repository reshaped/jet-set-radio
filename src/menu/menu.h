#ifndef JGR_DATA_MENU_H
#define JGR_DATA_MENU_H

#include "draw/sprites.h"

/* the garage carousel's tables hold an entry per item, in camera track order.
 * the structs let draw_garage_carousel and carousel_item_id copy one whole */
typedef struct {
    SpriteList **items[7];
} MenuSprites;
typedef struct {
    int ids[7];
} MenuCaptions;
typedef struct {
    signed char ids[7];
} MenuIds;

/* the sprites the carousel draws for an item. ITEM_CHALLENGE has no icon,
 * and the carousel draws none of them for it */
extern MenuSprites menu_icons;
extern MenuSprites menu_labels;
extern MenuSprites menu_overlays;
/* each item's caption, as an index into map_text */
extern MenuCaptions menu_captions;
/* the GarageScreen each item opens */
extern MenuIds menu_item_ids;
/* each camera track's frame at each item, then the track's end */
extern float menu_frames[8];
extern float menu_alternate_frames[8];

#endif
