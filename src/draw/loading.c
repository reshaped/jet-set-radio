/* the loading screen and the check of the disc. startup runs each once, before
 * it reads any archive */
#include "game.h"
#ifdef NONMATCHING
#include <shinobi.h>
#else
#include "archives/gdrom.h"
#include "task/pool.h"
#endif
#include "draw/texture_buffer.h"
#include "system/display.h"

/* where check_game_disc reads the disc's table of contents, which it then
 * ignores */
#define DISC_TOC_BUFFER ((void *)0x8cfc0000)
/* the lowest frame address check_game_disc accepts for 1ST_READ.BIN */
#define MIN_GAME_FILE_FAD 500000
/* where the loading picture's center lies on the screen, in pixels, and its
 * njDrawSprite2D priority */
#define LOADING_X 480.0F
#define LOADING_Y 288.0F
#define LOADING_PRIORITY -150.0F

void draw_loading_screen(void)
{
    void *buffer;
    TextureName texture;
    TextureList list = {0, 1};
#if defined(JGR_EU) || defined(JGR_JP)
    char *names[] = {"yomikomichu.PVR",   "yomikomichu_e.PVR",
                     "yomikomichu_g.PVR", "yomikomichu_f.PVR",
                     "yomikomichu_s.PVR", "yomikomichu_e.PVR"};
#endif

    list.textures = &texture;
    buffer = syMalloc(LOADING_TEXTURE_BYTES);
#ifdef NONMATCHING
    if (!buffer) {
        return;
    }
    njInitTextureBuffer((Sint8 *)buffer, LOADING_TEXTURE_BYTES);
#else
    njInitTextureBuffer(buffer, LOADING_TEXTURE_BYTES);
#endif
#if defined(JGR_EU) || defined(JGR_JP)
    njSetTextureName(&texture, names[language], 0, TEXTURE_GLOBAL_INDEX);
#else
    njSetTextureName(&texture, "yomikomichu.PVR", 0, TEXTURE_GLOBAL_INDEX);
#endif
    if (njLoadTexture(&list) == 1) {
        TextureSprite sprite;
        TextureFrame frame = {256, 256, 128, 128, 0, 0, 255, 255, 0, 0};

        sprite.list = &list;
        sprite.frame = &frame;
        sprite.angle = 0;
        sprite.sx = 1.0F;
        sprite.sy = 1.0F;
        sprite.x = LOADING_X;
        sprite.y = LOADING_Y;
        njDrawSprite2D(&sprite, 0, LOADING_PRIORITY, 0);
        njRenderStart();
        njFlipFrameBuffer();
        njFlipFrameBuffer();
    }
    syFree(buffer);
    njReleaseTexture(&list);
}

#ifdef NONMATCHING

void check_game_disc(void)
{
    GDFS file;
    Sint32 fad = 0;

    if (gdFsGetToc(GDFS_TOC_HD_AREA, DISC_TOC_BUFFER)) {
        exit_requested = 1;
    }
    file = gdFsOpen("1ST_READ.BIN", 0);
    if (!file || !gdFsGetFileFad(file, &fad) || fad < MIN_GAME_FILE_FAD) {
        exit_requested = 1;
    }
    gdFsClose(file);
}
#else
/* the head of GDFS's file handle, for its frame address. the port asks
 * gdFsGetFileFad instead */
struct GDS_FS_HANDLE {
    struct GDS_FS_WORK *wk;
    int fid;
    int fad;
};

void check_game_disc(void)
{
    GdFile *file;

    if (gdFsGetToc(GDFS_TOC_HD_AREA, DISC_TOC_BUFFER)) {
        exit_requested = 1;
    }
    file = gdFsOpen("1ST_READ.BIN", 0);
    if (!file || file->fad < MIN_GAME_FILE_FAD) {
        exit_requested = 1;
    }
    gdFsClose(file);
}
#endif
