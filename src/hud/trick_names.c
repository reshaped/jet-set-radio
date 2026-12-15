#include "hud/trick_display.h"

int trick_points[TRICK_POINTS_COUNT] = {
#include "content/trick_points.inc"
};
int combo_bonus[TRICK_BONUS_COUNT] = {
#include "content/combo_bonus.inc"
};

/* each field holds exactly one name and its NUL. JGR_JP's _jp names differ
 * from the other releases' */
#ifdef JGR_JP
#define JP_FIELD(name, jp_size, other_size) char name##_jp[jp_size]
#else
#define JP_FIELD(name, jp_size, other_size) char name##_jp[other_size]
#endif

static const struct {
    JP_FIELD(combo_suffix, 16, 16);
    JP_FIELD(farside_soul, 25, 21);
    JP_FIELD(farside_acid_soul, 34, 23);
    JP_FIELD(farside_x, 19, 27);
    JP_FIELD(backside_frontside, 37, 21);
    JP_FIELD(royal, 11, 9);
    JP_FIELD(unity, 11, 11);
    JP_FIELD(backside_full_torque, 41, 25);
    JP_FIELD(back_slide, 21, 15);
    JP_FIELD(farside_makio, 27, 25);
    JP_FIELD(farside_rock_mac, 33, 27);
    JP_FIELD(ally_oop_soul, 27, 17);
    JP_FIELD(soyal, 11, 9);
    JP_FIELD(ally_oop_miz, 25, 15);
    JP_FIELD(porn_star, 19, 13);
    JP_FIELD(ally_oop_makio, 29, 21);
    JP_FIELD(soul, 9, 7);
    JP_FIELD(acid_soul, 19, 9);
    JP_FIELD(x, 3, 13);
    JP_FIELD(frontside, 19, 23);
    JP_FIELD(backside_royal, 29, 23);
    JP_FIELD(backside_unity, 29, 25);
    JP_FIELD(full_torque, 23, 11);
    JP_FIELD(backside_back_slide, 39, 29);
    JP_FIELD(makio, 11, 11);
    JP_FIELD(rock_mac, 17, 13);
    JP_FIELD(farside_ally_oop_soul, 43, 25);
    JP_FIELD(farside_soyal, 27, 23);
    JP_FIELD(farside_ally_oop_miz, 41, 29);
    JP_FIELD(farside_porn_star, 35, 27);
    JP_FIELD(farside_ally_oop_makio, 45, 35);
    JP_FIELD(front_flip, 21, 17);
    JP_FIELD(back_flip, 19, 15);
    JP_FIELD(spin_360, 7, 7);
    JP_FIELD(spin_720, 7, 7);
    JP_FIELD(spin_1080, 9, 9);
    JP_FIELD(judo, 9, 11);
    JP_FIELD(abstract_360, 25, 21);
    JP_FIELD(stale_fish, 21, 19);
    JP_FIELD(shifty, 13, 11);
    JP_FIELD(judo_back_flip, 29, 27);
    JP_FIELD(method_back_flip, 33, 25);
    JP_FIELD(rocket, 13, 9);
    JP_FIELD(karate, 13, 7);
    JP_FIELD(flying_kite, 23, 9);
    JP_FIELD(method, 13, 9);
    JP_FIELD(misty_flip, 21, 11);
    JP_FIELD(back_flip_180, 27, 21);
    JP_FIELD(spin_540, 7, 7);
    JP_FIELD(spin_900, 7, 7);
    JP_FIELD(spin_1260, 9, 9);
    JP_FIELD(judo_180, 17, 17);
    JP_FIELD(abstract_540, 25, 21);
    JP_FIELD(stale_fish_180, 29, 25);
    JP_FIELD(shifty_180, 21, 17);
    JP_FIELD(judo_back_flip_180, 37, 33);
    JP_FIELD(method_back_flip_180, 41, 31);
    JP_FIELD(rocket_180, 21, 15);
    JP_FIELD(karate_180, 21, 13);
    JP_FIELD(flying_kite_540, 31, 15);
    JP_FIELD(method_540, 21, 15);
    JP_FIELD(wall_ride, 19, 15);
    JP_FIELD(spin_180, 7, 7);
    JP_FIELD(turn, 9, 7);

    char farside_soul_en[13];
    char farside_acid_soul_en[18];
    char farside_x_en[10];
    char backside_frontside_en[19];
    char royal_en[6];
    char unity_en[6];
    char backside_full_torque_en[21];
    char back_slide_en[11];
    char farside_makio_en[14];
    char farside_rock_mac_en[17];
    char ally_oop_soul_en[14];
    char soyal_en[6];
    char ally_oop_miz_en[13];
    char porn_star_en[10];
    char ally_oop_makio_en[15];
    char soul_en[5];
    char acid_soul_en[10];
    char x_en[2];
    char frontside_en[10];
    char backside_royal_en[15];
    char backside_unity_en[15];
    char full_torque_en[12];
    char backside_back_slide_en[20];
    char makio_en[6];
    char rock_mac_en[9];
    char farside_ally_oop_soul_en[22];
    char farside_soyal_en[14];
    char farside_ally_oop_miz_en[21];
    char farside_porn_star_en[18];
    char farside_ally_oop_makio_en[23];
    char front_flip_en[11];
    char back_flip_en[10];
    char spin_360_en[4];
    char spin_720_en[4];
    char spin_1080_en[5];
    char judo_en[5];
    char abstract_360_en[13];
    char stale_fish_en[11];
    char shifty_en[7];
    char judo_back_flip_en[15];
    char method_back_flip_en[17];
    char rocket_en[7];
    char karate_en[7];
    char flying_kite_en[12];
    char method_en[7];
    char misty_flip_en[11];
    char back_flip_180_en[14];
    char spin_540_en[4];
    char spin_900_en[4];
    char spin_1260_en[5];
    char judo_180_en[9];
    char abstract_540_en[13];
    char stale_fish_180_en[15];
    char shifty_180_en[11];
    char judo_back_flip_180_en[19];
    char method_back_flip_180_en[21];
    char rocket_180_en[11];
    char karate_180_en[11];
    char flying_kite_540_en[16];
    char method_540_en[11];
    char wall_ride_en[10];
    char spin_180_en[4];
    char turn_en[5];
} trick_text = {
#include "content/trick_text.inc"
};

const char *combo_suffix[1] = {
    trick_text.combo_suffix_jp,
};
const char *grind_jp[GRIND_NAME_COUNT] = {
    trick_text.farside_soul_jp,
    trick_text.farside_acid_soul_jp,
    trick_text.farside_x_jp,
    trick_text.backside_frontside_jp,
    trick_text.royal_jp,
    trick_text.unity_jp,
    trick_text.backside_full_torque_jp,
    trick_text.back_slide_jp,
    trick_text.farside_makio_jp,
    trick_text.farside_rock_mac_jp,
    trick_text.ally_oop_soul_jp,
    trick_text.soyal_jp,
    trick_text.ally_oop_miz_jp,
    trick_text.porn_star_jp,
    trick_text.ally_oop_makio_jp,
};
const char *grind_alt_jp[GRIND_NAME_COUNT] = {
    trick_text.soul_jp,
    trick_text.acid_soul_jp,
    trick_text.x_jp,
    trick_text.frontside_jp,
    trick_text.backside_royal_jp,
    trick_text.backside_unity_jp,
    trick_text.full_torque_jp,
    trick_text.backside_back_slide_jp,
    trick_text.makio_jp,
    trick_text.rock_mac_jp,
    trick_text.farside_ally_oop_soul_jp,
    trick_text.farside_soyal_jp,
    trick_text.farside_ally_oop_miz_jp,
    trick_text.farside_porn_star_jp,
    trick_text.farside_ally_oop_makio_jp,
};
const char *air_jp[AIR_NAME_COUNT] = {
    trick_text.front_flip_jp,
    trick_text.back_flip_jp,
    trick_text.spin_360_jp,
    trick_text.spin_720_jp,
    trick_text.spin_1080_jp,
    trick_text.judo_jp,
    trick_text.abstract_360_jp,
    trick_text.stale_fish_jp,
    trick_text.shifty_jp,
    trick_text.judo_back_flip_jp,
    trick_text.method_back_flip_jp,
    trick_text.rocket_jp,
    trick_text.karate_jp,
    trick_text.flying_kite_jp,
    trick_text.method_jp,
    trick_text.misty_flip_jp,
    trick_text.back_flip_180_jp,
    trick_text.spin_540_jp,
    trick_text.spin_900_jp,
    trick_text.spin_1260_jp,
    trick_text.judo_180_jp,
    trick_text.abstract_540_jp,
    trick_text.stale_fish_180_jp,
    trick_text.shifty_180_jp,
    trick_text.judo_back_flip_180_jp,
    trick_text.method_back_flip_180_jp,
    trick_text.rocket_180_jp,
    trick_text.karate_180_jp,
    trick_text.flying_kite_540_jp,
    trick_text.method_540_jp,
};
const char *wall_jp[1] = {
    trick_text.wall_ride_jp,
};
const char *spin_jp[1] = {
    trick_text.spin_180_jp,
};
const char *turn_jp[1] = {
    trick_text.turn_jp,
};
const char *grind_en[GRIND_NAME_COUNT] = {
    trick_text.farside_soul_en,
    trick_text.farside_acid_soul_en,
    trick_text.farside_x_en,
    trick_text.backside_frontside_en,
    trick_text.royal_en,
    trick_text.unity_en,
    trick_text.backside_full_torque_en,
    trick_text.back_slide_en,
    trick_text.farside_makio_en,
    trick_text.farside_rock_mac_en,
    trick_text.ally_oop_soul_en,
    trick_text.soyal_en,
    trick_text.ally_oop_miz_en,
    trick_text.porn_star_en,
    trick_text.ally_oop_makio_en,
};
const char *grind_alt_en[GRIND_NAME_COUNT] = {
    trick_text.soul_en,
    trick_text.acid_soul_en,
    trick_text.x_en,
    trick_text.frontside_en,
    trick_text.backside_royal_en,
    trick_text.backside_unity_en,
    trick_text.full_torque_en,
    trick_text.backside_back_slide_en,
    trick_text.makio_en,
    trick_text.rock_mac_en,
    trick_text.farside_ally_oop_soul_en,
    trick_text.farside_soyal_en,
    trick_text.farside_ally_oop_miz_en,
    trick_text.farside_porn_star_en,
    trick_text.farside_ally_oop_makio_en,
};
const char *air_en[AIR_NAME_COUNT] = {
    trick_text.front_flip_en,
    trick_text.back_flip_en,
    trick_text.spin_360_en,
    trick_text.spin_720_en,
    trick_text.spin_1080_en,
    trick_text.judo_en,
    trick_text.abstract_360_en,
    trick_text.stale_fish_en,
    trick_text.shifty_en,
    trick_text.judo_back_flip_en,
    trick_text.method_back_flip_en,
    trick_text.rocket_en,
    trick_text.karate_en,
    trick_text.flying_kite_en,
    trick_text.method_en,
    trick_text.misty_flip_en,
    trick_text.back_flip_180_en,
    trick_text.spin_540_en,
    trick_text.spin_900_en,
    trick_text.spin_1260_en,
    trick_text.judo_180_en,
    trick_text.abstract_540_en,
    trick_text.stale_fish_180_en,
    trick_text.shifty_180_en,
    trick_text.judo_back_flip_180_en,
    trick_text.method_back_flip_180_en,
    trick_text.rocket_180_en,
    trick_text.karate_180_en,
    trick_text.flying_kite_540_en,
    trick_text.method_540_en,
};
const char *wall_en[1] = {
    trick_text.wall_ride_en,
};
const char *spin_en[1] = {
    trick_text.spin_180_en,
};
const char *turn_en[1] = {
    trick_text.turn_en,
};

/* every language but LANGUAGE_JAPANESE takes the English names */
#define BY_LANGUAGE(group)                                                     \
    {group##_jp, group##_en, group##_en, group##_en, group##_en, group##_en}

const char **grind_names[LANGUAGE_COUNT] = BY_LANGUAGE(grind);
const char **grind_alt_names[LANGUAGE_COUNT] = BY_LANGUAGE(grind_alt);
const char **air_names[LANGUAGE_COUNT] = BY_LANGUAGE(air);
const char **wall_names[LANGUAGE_COUNT] = BY_LANGUAGE(wall);
const char **spin_names[LANGUAGE_COUNT] = BY_LANGUAGE(spin);
const char **turn_names[LANGUAGE_COUNT] = BY_LANGUAGE(turn);
