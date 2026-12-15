/* the skater's surface filters. each lists the surface tags it accepts */
#include "player/contact_tags.h"

int secondary_hit_tags[] = {1, 2, 4, 18, 27, 10, 55, 56, -1};
int hit_tag_11[] = {11, -1};
int ground_alt_bounds_tags[] = {0,  16, 23, 25, 14, 47, 49, 51, 13,
                                40, 42, 44, 32, 33, 35, 37, 53, -1};
int hit_tags_5_31_61[] = {5, 31, 61, -1};
int hit_tags_15_20_22_58_60[] = {15, 20, 22, 58, 60, -1};

#define COMMON_TAGS                                                            \
    16, 17, 23, 24, 25, 26, 14, 46, 47, 48, 49, 50, 51, 52, 13, 39, 40, 41,    \
        42, 43, 44, 45, 32, 30, 33, 34, 35, 36, 37, 38
/* test_player_ground and test_player_air align the skater to the edge of a
 * hit with one of these tags. either can then return CONTACT_GRIND */
#define GRIND_TAGS 3, 15, 19, 20, 57, 58, 59, 60

/* player_ground_state passes test_player_ground one of three filters, by
 * primary_tag. on tag 10 it is contact_tags_no_53_54. on tag 53 or 54 it is
 * contact_tags_no_10. on any other tag it is contact_tags.
 * player_grind_state passes all_contact_tags_no_12 */
int contact_tags[] = {0,           6,  5,  31, 9,  10, 12,
                      COMMON_TAGS, 53, 54, 55, 56, 61, -1};
int all_contact_tags_no_12[] = {0,  6,  5,  31, 9,          10, COMMON_TAGS,
                                53, 54, 55, 56, GRIND_TAGS, 61, -1};
int contact_tags_no_10[] = {0,  6,  5,  31, 9,  12, COMMON_TAGS,
                            53, 54, 55, 56, 61, -1};
int hit_tags_53_54[] = {53, 54, -1};
int contact_tags_no_53_54[] = {0,  6,           5,  31, 9,  10,
                               12, COMMON_TAGS, 55, 56, 61, -1};

int hit_tag_10[] = {10, -1};
int hit_tags_10_9[] = {10, 9, -1};
int angle_checked_tags[] = {55, 56, -1};
int all_contact_tags[] = {0,  6,  5,  31, 9,          10, 12, COMMON_TAGS,
                          53, 54, 55, 56, GRIND_TAGS, 61, -1};
int hit_tag_12[] = {12, -1};
int grind_tags[] = {GRIND_TAGS, -1};

int secondary_contact_tags[] = {1, 2, 4, 18, 27, 55, 56, -1};
int secondary_contact_tags_narrow[] = {1, 4, 18, 55, 56, -1};
int hit_tag_27[] = {27, -1};
int all_secondary_hit_tags[] = {1, 2, 4, 11, 18, 27, 10, 55, 56, -1};
int wall_ride_tags[] = {4, -1};
int secondary_tags_no_4_10[] = {1, 2, 11, 18, 27, 55, 56, -1};
int hit_tag_7[] = {7, -1};
int water_tags[] = {8, -1};

int raise_camera_on_drop_tags[] = {5,  31, 13, 39, 40, 41, 42, 43, 44, 45,
                                   32, 30, 33, 34, 35, 36, 37, 38, -1};
int reverse_air_tilt_tags[] = {14, 46, 47, 48, 49, 50, 51, 52, 32, 30, 33,
                               34, 35, 36, 37, 38, 57, 58, 59, 60, -1};

int hit_tag_18[] = {18, -1};
int contact_effect_8_tags[] = {16, 17, 47, 48, 40, 41, 33, 34, 56, -1};
int hit_tags_3_15[] = {3, 15, -1};
int hit_tag_61[] = {61, -1};
