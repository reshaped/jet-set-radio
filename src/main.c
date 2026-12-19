/* the game's startup, its main loop, and its exit to the browser or the boot
 * ROM */
#include "draw/render.h"
#include "sound/resources.h"
#include "archives/adxf.h"
#include "system/display.h"
#include "archives/gdrom.h"
#include "system/config.h"
#include "draw/ninja_state.h"
#include "game.h"
#include "draw/texture_buffer.h"
#include "archives/archives.h"
#include "task/scene.h"
#include "task/pool.h"
#include "system/system.h"
#include "input/peripheral.h"
#if defined(DREAMCAST) && defined(NONMATCHING)
#include "collision/query.h"
#endif

/* read the browser's loader from the disc and run sbExitSystem. then call
 * syBtExit if the read failed, and the loader otherwise */
int SwitchToPassport(void);

int display_enabled;
int game_initialized;
int exit_requested;
int tray_open;
int language;

void main(void)
{
    tray_open = 0;
    game_initialized = 0;
    exit_requested = 0;
    game_init();
    game_initialized = 1;

    for (;;) {
        if (exit_requested || tray_open) {
            break;
        }
        if (game_frame() < 0 || passport_requested()) {
            break;
        }
        /* when render_enabled holds, game_frame's submit_frame has already
         * called njRenderStart */
        if (!render_enabled()) {
            njRenderStart();
        }
        if (display_enabled) {
            njFlipFrameBuffer();
        }
        pdExecPeripheralServer();
        if (gdFsGetDrvStat() == GD_DRIVE_OPEN) {
            tray_open = 1;
        }
    }

    if (passport_requested() && !tray_open && !exit_requested) {
        game_shutdown();
        for (;;) {
            GdFile *handle;
            int status;
            gdFsReqDrvStat();
            handle = gdFsGetSysHn();
            while (gdFsGetStat(handle) != GD_REQUEST_COMPLETE) {
            }
            status = gdFsGetDrvStat();
            if (status == GD_DRIVE_OPEN) {
                break;
            }
            if ((unsigned)(status - 1) <= 1) {
#if defined(JGR_EU) && !defined(JGR_PAL50)
                njChangeSystem(VIDEO_50_HZ, FRAMEBUFFER_RGB565,
                               FLIP_EVERY_OTHER_VBLANK);
#endif
                SwitchToPassport();
                break;
            }
        }
    }
    /* @bug game_shutdown has already run when the tray opens during the wait
     * for the drive. game_finish runs it again, and finish_pool frees pool a
     * second time */
    game_finish();
    syBtExit();
}

void game_init(void)
{
    Task *parent;

    njSetBorderColor(0);
    if (syCblCheck() == CABLE_VGA) {
        sbInitSystem(VIDEO_VGA, FRAMEBUFFER_RGB565, FLIP_EVERY_OTHER_VBLANK);
    } else {
#ifdef JGR_PAL50
        sbInitSystem(VIDEO_GAME_50_HZ, FRAMEBUFFER_RGB565,
                     FLIP_EVERY_OTHER_VBLANK);
#else
        sbInitSystem(VIDEO_60_HZ, FRAMEBUFFER_RGB565, FLIP_EVERY_OTHER_VBLANK);
#endif
    }
    njInitVertexBuffer(250000, 150000, -100000, 100000, 50000);
    check_game_disc();
    init_pool();
    njInitMatrix(matrix_stack, MATRIX_STACK_DEPTH, 0);
    njInit3D(NINJA_VERTEX_BUFFER, NINJA_VERTEX_CAPACITY);
    njInitTexture(texture_memory, TEXTURE_CAPACITY);
    njInitPrint(0, 0, 0);
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    njPrintSize(16);
#if defined(JGR_JP) || defined(JGR_EU)
    syCfgInit(SYSTEM_CONFIG_WORK);
    syCfgGetLanguage(&language);
    switch (language) {
    case LANGUAGE_JAPANESE:
#ifdef JGR_JP
        language = LANGUAGE_JAPANESE;
#else
        language = LANGUAGE_ENGLISH;
#endif
        break;
    default:
    case LANGUAGE_ENGLISH:
        language = LANGUAGE_ENGLISH;
        break;
    case LANGUAGE_GERMAN:
        language = LANGUAGE_GERMAN;
        break;
    case LANGUAGE_FRENCH:
        language = LANGUAGE_FRENCH;
        break;
    case LANGUAGE_SPANISH:
        language = LANGUAGE_SPANISH;
        break;
    case LANGUAGE_ITALIAN:
        language = LANGUAGE_ENGLISH;
        break;
    }
    syCfgExit();
#endif
    draw_loading_screen();

    display_enabled = 0;
#if !defined(JGR_JP) && !defined(JGR_EU)
    language = LANGUAGE_ENGLISH;
#endif
    init_passport();
    init_resources();
    load_partitions();
    init_task_system();
    init_game_files();
    parent = create_task(
        0, (TaskCallback)main_task_update, (TaskCallback)main_task_draw,
        (TaskCallback)main_task_init, (TaskCallback)main_task_destroy,
        sizeof(MainTask), TASK_MAIN,
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
    create_task(parent, (TaskCallback)scene_update, 0, (TaskCallback)scene_init,
                0, sizeof(Scene), TASK_SCENE, TASK_WHEN_DISABLED);
    start_game();
}

#ifdef NONMATCHING
/* the port's tick, which may draw an interpolated picture first */
int port_frame(void);

int game_frame(void)
{
    return port_frame();
}
#else
int game_frame(void)
{
    update_peripherals();
    update_game();
    if (display_enabled) {
        begin_display();
        draw_frame();
        end_display();
    }
    if (render_enabled()) {
        submit_frame();
    }
    return 0;
}
#endif

void game_finish(void)
{
    game_shutdown();
    sbExitSystem();
}

void game_shutdown(void)
{
    ADXF_Finish();
    shutdown_task_system();
#if defined(DREAMCAST) && defined(NONMATCHING)
    release_collisions();
#endif
    njExitPrint();
    njExitTexture();
    free_resources();
    finish_pool();
}
