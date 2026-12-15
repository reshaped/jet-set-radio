#ifndef JGR_SYSTEM_DISPLAY_H
#define JGR_SYSTEM_DISPLAY_H

/* syCblCheck's results: SYE_CBL_VGA and SYE_CBL_PAL in sdk/include/shinobi.h */
enum { CABLE_VGA = 1, CABLE_PAL = 2 };
/* the display modes sbInitSystem and njChangeSystem take. the 50 Hz game runs
 * in VIDEO_GAME_50_HZ. the selector, and the European 60 Hz game as it hands
 * over to the browser, use VIDEO_50_HZ */
enum {
    VIDEO_VGA = 49,
    VIDEO_60_HZ = 0x38,
    VIDEO_50_HZ = 0x2007a,
    VIDEO_GAME_50_HZ = 0x6007a
};
/* the frame buffer format sbInitSystem and njChangeSystem take, the SDK's
 * NJD_FRAMEBUFFER_MODE_RGB565 */
#define FRAMEBUFFER_RGB565 0
/* the vsync counts sbInitSystem and njChangeSystem take. each is the vertical
 * blanks between flips of the frame buffer */
#define FLIP_EVERY_VBLANK 1
#define FLIP_EVERY_OTHER_VBLANK 2

#define NINJA_VERTEX_BUFFER ((void *)0x8ce00000)
enum { NINJA_VERTEX_CAPACITY = 0xd55, LOADING_TEXTURE_BYTES = 0x20800 };

/* Ninja's calls, declared with the game's types. sdk/include/ninja.h declares
 * each but njFlipFrameBuffer, njSetColorClamp and njStopDisplay */
void njChangeSystem(int mode, int frame, int count);
void njExitPrint(void);
void njExitTexture(void);
void njInit3D(void *buffer, int count);
void njInitMatrix(void *stack, int count, int flag);
void njInitPrint(void *texture, unsigned size, unsigned attributes);
void njInitTexture(void *list, unsigned count);
/* size is the buffer's length in bytes. the port declares njInitTextureBuffer
 * with Ninja's types */
#ifdef NONMATCHING
#include <sg_xpt.h>
void njInitTextureBuffer(Sint8 *buffer, Uint32 size);
#else
void njInitTextureBuffer(void *buffer, int size);
#endif
void njRenderStart(void);
void njFlipFrameBuffer(void);
/* high and low are the clamp's bounds, as packed ARGB colors */
void njSetColorClamp(unsigned high, unsigned low);
/* op, om, tp, tm and pt size the opaque, opaque modifier, translucent,
 * translucent modifier and punch-through vertex lists, in words. the first of
 * op, tp and pt that is negative leaves its list unbuffered, with 2V latency.
 * Ninja then counts it as 100 words */
void njInitVertexBuffer(int op, int om, int tp, int tm, int pt);
void njPrint(int position, const char *format, ...);
void njPrintColor(unsigned color);
/* size is the side of njPrint's square characters, in pixels. njInitPrint
 * sets it to 8 */
void njPrintSize(unsigned short size);
void njReleaseTextureAll(void);
void njSetBorderColor(unsigned color);
void njSetVSyncFunction(void (*callback)(void));
void njStopDisplay(void);
void njWaitVSync(void);

#endif
