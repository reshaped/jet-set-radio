/* stage surface tag lists, each ended by a negative tag */
#ifndef JGR_PLAYER_CONTACT_TAGS_H
#define JGR_PLAYER_CONTACT_TAGS_H

/* resolve_player_capsules moves the skater horizontally out of hits on
 * secondary_hit_tags and vertically out of hits on hit_tag_11. on a tag of
 * ground_alt_bounds_tags, player_update_ground registers
 * bounds[BOUNDS_GROUND_ALT] */
extern int secondary_hit_tags[], hit_tag_11[];
extern int ground_alt_bounds_tags[], hit_tags_5_31_61[];
extern int hit_tags_15_20_22_58_60[], contact_tags[], all_contact_tags_no_12[];
extern int contact_tags_no_10[], hit_tags_53_54[], contact_tags_no_53_54[];
extern int hit_tag_10[], hit_tags_10_9[], angle_checked_tags[];
extern int all_contact_tags[], hit_tag_12[], grind_tags[];

extern int secondary_contact_tags[], secondary_contact_tags_narrow[];
extern int hit_tag_27[], all_secondary_hit_tags[], wall_ride_tags[];
extern int secondary_tags_no_4_10[], hit_tag_7[], water_tags[];

extern int raise_camera_on_drop_tags[], reverse_air_tilt_tags[];
extern int hit_tag_18[], contact_effect_8_tags[], hit_tags_3_15[];

/* a surface hit on tag 61 sets collision_offset to 0. any other tag sets it to
 * the surface's displacement */
extern int hit_tag_61[];

#endif
