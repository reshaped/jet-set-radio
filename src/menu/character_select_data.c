#include "archives/buffers.h"
#include "menu/character_select_draw.h"
#include "draw/sprite_quad.h"
#include "menu/challenge_data.h"

/* the names lie back to back, each array sized to its name and NUL. the image
 * holds character_names before them, so character_text is defined last.
 * nothing reads character_names */
typedef struct {
    char beat[12];
    char gum[4];
    char corn[5];
    char combo[6];
    char code[5];
    char nuts[5];
    char reco[5];
    char bis[4];
    char yo_yo[6];
    char plug[12];
    char poison_jam[13];
    char love_shockers[13];
    char noise_tanks[13];
    char goji[5];
    char pots[5];
    char reserved[7];
} CharacterNames;

extern CharacterNames character_text;

char *character_names[] = {
    character_text.beat,        character_text.gum,
    character_text.corn,        character_text.combo,
    character_text.code,        character_text.nuts,
    character_text.reco,        character_text.bis,
    character_text.yo_yo,       character_text.plug,
    character_text.poison_jam,  character_text.love_shockers,
    character_text.noise_tanks, character_text.goji,
    character_text.pots,
};

#define SPR(offset) ((SpriteList **)(demo_buffer + (offset)))
#define MODEL(offset) ((Model **)(demo_buffer + (offset)))

SpriteList **character_panels[] = {
    SPR(0x358), SPR(0x394), SPR(0x380), SPR(0x37c), SPR(0x378),
    SPR(0x3ac), SPR(0x410), SPR(0x35c), SPR(0x4a0), SPR(0x3d4),
    SPR(0x3d8), SPR(0x39c), SPR(0x3a8), SPR(0x4a8), SPR(0x4ac)};

SpriteList **character_labels[] = {
    SPR(0x444), SPR(0x458), SPR(0x454), SPR(0x450), SPR(0x44c),
    SPR(0x464), SPR(0x470), SPR(0x448), SPR(0x484), SPR(0x468),
    SPR(0x46c), SPR(0x45c), SPR(0x460), SPR(0x4b0), SPR(0x4b4)};

Model **character_camera_origins[] = {
    MODEL(0x018), MODEL(0x048), MODEL(0x038), MODEL(0x028), MODEL(0x01c),
    MODEL(0x020), MODEL(0x024), MODEL(0x02c), MODEL(0x03c), MODEL(0x030),
    MODEL(0x034), MODEL(0x044), MODEL(0x014), MODEL(0x010), MODEL(0x040)};

Model **character_camera_targets[] = {
    MODEL(0x05c), MODEL(0x08c), MODEL(0x07c), MODEL(0x06c), MODEL(0x060),
    MODEL(0x064), MODEL(0x068), MODEL(0x070), MODEL(0x080), MODEL(0x074),
    MODEL(0x078), MODEL(0x088), MODEL(0x058), MODEL(0x054), MODEL(0x084)};

int slot_by_skater[] = {0, 7, 12, 14, 3, 8, 13, 2, 10, 9, 4, 6, 5, 11, 1};

static SpritePoint stats_left[] = {{376, 296}, {376, 328}, {376, 360}};
static SpritePoint stats_right[] = {{412, 296}, {412, 328}, {412, 360}};

SpritePoint *character_stat_positions[] = {stats_left,  stats_right,
                                           stats_right, stats_right,
                                           stats_right, stats_right};

CharacterVoiceIds character_voice_ids = {{SKATER_VOICE_IDS, 14, 13, 0, 10}};
int character_voice_ticks[] = {108, 142, 126, 125, 125, 123, 124, 128,
                               116, 120, 0,   0,   0,   0,   120};

CharacterNames character_text = {
#include "content/character_text.inc"
    {0},
};
