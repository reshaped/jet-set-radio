#include "archives/buffers.h"
#include "hud/trick_display.h"
#include "menu/results.h"
#include "motion/motion.h"
#include "draw/game_buffer.h"

int trick_point_total[2] = {0};

/* each LAYOUT_ row holds a flag per RESULT_ line, and a nonzero flag shows
 * the line */
signed char layout_flags[6][RESULT_FLAG_COUNT] = {
    {1, 1, 1, 1, 1, 1, 1, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 1, 0},
    {1, 1, 1, 1, 1, 1, 1, 0, 0}, {1, 1, 1, 1, 0, 1, 1, 0, 0},
    {1, 0, 1, 0, 1, 1, 0, 0, 1}, {0, 0, 0, 0, 0, 0, 0, 0, 0}};
signed char result_layouts[10] = {
    LAYOUT_STORY,     LAYOUT_GRAFFITI,  LAYOUT_TECHNIQUE, LAYOUT_STORY,
    LAYOUT_CHALLENGE, LAYOUT_CHALLENGE, LAYOUT_CHALLENGE, LAYOUT_STORY,
    LAYOUT_CRUSH,     LAYOUT_EMPTY};

/* slots of game_buffer, which holds GAME.AFS member 0 */
#define MODEL_SLOT(i) ((Model **)ASSET_SLOT(game_buffer, i))
#define KEYS_SLOT(i) ((KeyMotion **)ASSET_SLOT(game_buffer, i))

Model **rank_models[] = {MODEL_SLOT(42),
                         MODEL_SLOT(34),
                         MODEL_SLOT(29),
                         MODEL_SLOT(40),
                         MODEL_SLOT(35),
                         MODEL_SLOT(32),
                         0};
KeyMotion **rank_motions[] = {KEYS_SLOT(57),
                              KEYS_SLOT(49),
                              KEYS_SLOT(44),
                              KEYS_SLOT(55),
                              KEYS_SLOT(50),
                              KEYS_SLOT(47),
                              0};
KeyMotion **rank_award_motions[] = {KEYS_SLOT(67),
                                    KEYS_SLOT(62),
                                    KEYS_SLOT(59),
                                    KEYS_SLOT(66),
                                    KEYS_SLOT(63),
                                    KEYS_SLOT(61),
                                    0};

/* the skaters' names in Shift JIS, as the image lays them out.
 * SKATER_POISON_JAM to SKATER_POTS share one name, three fullwidth question
 * marks */
typedef struct {
#ifdef JGR_JP
    char jp_beat[9];
    char jp_gum[7];
    char jp_tab[9];
    char jp_combo[11];
    char jp_slate[9];
    char jp_piranha[11];
    char jp_cube[9];
    char jp_mew[7];
    char jp_yo_yo[11];
    char jp_garam[11];
    char unknown[7];
    char intl_tab[7];
    char intl_slate[11];
    char intl_piranha[15];
    char intl_mew[7];
#else
    char jp_beat[7];
    char jp_gum[5];
    char jp_tab[7];
    char jp_combo[7];
    char jp_slate[7];
    char jp_piranha[9];
    char jp_cube[9];
    char jp_mew[5];
    char jp_yo_yo[9];
    char jp_garam[7];
    char unknown[7];
    char intl_beat[9];
    char intl_gum[7];
    char intl_tab[7];
    char intl_combo[11];
    char intl_slate[11];
    char intl_piranha[15];
    char intl_cube[9];
    char intl_mew[7];
    char intl_yo_yo[11];
    char intl_garam[11];
#endif
} CharacterNames;

static CharacterNames names;

#define HIDDEN_NAMES                                                           \
    names.unknown, names.unknown, names.unknown, names.unknown, names.unknown

static char *jp_names[] = {names.jp_beat,  names.jp_gum,   names.jp_tab,
                           names.jp_combo, names.jp_slate, names.jp_piranha,
                           names.jp_cube,  names.jp_mew,   names.jp_yo_yo,
                           names.jp_garam, HIDDEN_NAMES};

static char *intl_names[] = {
#ifdef JGR_JP
    names.jp_beat,    names.jp_gum,       names.intl_tab, names.jp_combo,
    names.intl_slate, names.intl_piranha, names.jp_cube,  names.intl_mew,
    names.jp_yo_yo,   names.jp_garam,     HIDDEN_NAMES};
#else
    names.intl_beat,  names.intl_gum,     names.intl_tab,  names.intl_combo,
    names.intl_slate, names.intl_piranha, names.intl_cube, names.intl_mew,
    names.intl_yo_yo, names.intl_garam,   HIDDEN_NAMES};
#endif

char **select_names[] = {jp_names,   intl_names, intl_names,
                         intl_names, intl_names, intl_names};

int result_camera_events[15] = {-1, 13, 14, 12, 45, 11, 56, 81,
                                70, 51, -1, -1, -1, -1, 69};

/* the tally and the time screen each read their own copy of the same counts */
#define VOICE_TIMES                                                            \
    {108, 142, 126, 125, 125, 123, 124, 128, 116, 120, 110, 120, 115, 120, 120}
int tally_voice_frames[15] = VOICE_TIMES;
int time_voice_ticks[15] = VOICE_TIMES;

Vec3 rank_origin = {0, 0, -1.5F};
Vec3 title_origin = {0, 0, -1.5F};
Vec3 record_origin = {0, -0.05F, -1.5F};

static CharacterNames names = {
#include "content/player_names.inc"
};
