#ifndef JGR_TEXTURES_ARCHIVES_H
#define JGR_TEXTURES_ARCHIVES_H

#include "textures/texture.h"

/* each table binds the lists of one AFS member. a list's set_nnn suffix is
 * its index in its table. a table named name_mm_textures binds member mm of
 * partition NAME. an image points at its bytes where its member's read puts
 * them (archives/requests.c) */

/* the tables archives/enemy.c pairs with the next ENEMY.AFS member, which
 * holds the models. the enemy loader adds to each bound image the offset of
 * the slot it reads the member into. destroy_enemy_loader takes that offset
 * off each image again */
extern TextureBinding police_textures[];
extern TextureBinding riot_police_textures[];
extern TextureBinding dog_textures[];
extern TextureBinding killer_textures[];
extern TextureBinding bomb_textures[];
extern TextureBinding karate_textures[];
extern TextureBinding parachutist_textures[];
extern TextureBinding rocket_textures[];
extern TextureBinding fire_squad_textures[];
extern TextureBinding tank_textures[];
extern TextureBinding patrol_car_textures[];
extern TextureBinding police_bike_textures[];
extern TextureBinding helicopter_textures[];
extern TextureBinding sedan_textures[];
extern TextureBinding alternate_helicopter_textures[];
extern TextureBinding sniper_textures[];
extern TextureBinding onishima_textures[];
extern TextureBinding turban_textures[];
extern TextureBinding denki_textures[];
extern TextureBinding love_shockers_textures[];
extern TextureBinding poison_jam_textures[];
extern TextureBinding noise_tanks_textures[];

/* the even ENEMY.AFS members from 44 to 52. a stage's reads load them with
 * its scene textures, not into an enemy slot. they stay loaded while the
 * enemy slots change */
extern TextureBinding enemy_fx_textures[];
extern TextureBinding crowd_a_textures[];
extern TextureBinding crowd_b_textures[];
extern TextureBinding crowd_c_textures[];
extern TextureBinding crowd_e_textures[];

/* the two pages of member 0 of FONTMAIN, FONTBASIC and FONTSIMPLE, for
 * set_text_font's fonts 0, 1 and 2. text/font_textures.c defines them */
extern TextureBinding font_textures_0[];
extern TextureBinding font_textures_1[];
extern TextureBinding font_textures_2[];

extern TextureBinding game_01_textures[];
extern TextureBinding garage_00_textures[];
extern TextureBinding garage_02_textures[];
extern TextureBinding markedit_00_textures[];
extern TextureBinding promo_00_textures[];
extern TextureBinding segalogo_00_textures[];
extern TextureBinding segalogo_01_textures[];
extern TextureBinding segalogo_02_textures[];
extern TextureBinding segalogo_03_textures[];

/* scenery bound as whole lists when the stage loads. Shibuya, Kogane and
 * Benten bind theirs one name at a time, by TextureBatch */
extern TextureBinding stage5_01_textures[];
extern TextureBinding stage6_01_textures[];
extern TextureBinding stagelast_00_textures[];

extern TextureBinding sysoption_02_textures[];
extern TextureBinding title_01_textures[];
extern TextureBinding tutorial_01_textures[];

#endif
