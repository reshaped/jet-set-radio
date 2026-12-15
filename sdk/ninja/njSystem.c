/* Ninja's display setup, vertex buffer, frame flip and render state */
#define KAMUI_111
#include <kamui.h>
#include <ninja.h>
#include <machine.h>
#include <sg_chain.h>
#include <sg_syg2.h>
#include <sy_g2_work.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "ninja/njkamui.h"
#ifdef NONMATCHING
#include "ninja/njcnkparams.h"
#endif

extern KMVERTEXCONTEXT _nj_context_[NJD_CONTEXT_MAX];
extern Uint32 _nj_ctx_color_mode_[NJD_CONTEXT_MAX];
extern KMVERTEXCONTEXT _nj_background_ctx_;
extern KMSYSTEMCONFIGSTRUCT _nj_SystemConfigStruct_;
extern PKMSURFACEDESC _nj_ppSurfaceArray[2];

#define SYNC_STATUS (*(volatile Uint32 *)0xa05f810c)
#define SYNC_LINE 0x3ff
#define FIFO_STATUS (*(volatile Uint32 *)0xa05f688c)
#define FIFO_SH4 0x20
#define G2_DMA_START 1
#define G2_DMA_SUSPEND 1
#define G2_DMA_RESUME 0
#define G2_DMA_ADDRESS 0xa05f7800
#define SB_REVISION (*(volatile Uint32 *)0xa05f689c)
#define BUS_REVISION_MASK 0xff
#define BUS_REVISION_MIN 10
#define BORDER_ORANGE 0xffff6600
#define RAM_P1 0x8c000000
#define VIDEO_CONTROL (*(volatile Uint32 *)0xa05f80e8)
#define VIDEO_BLANK 8
#define INT_STATUS (*(volatile Uint32 *)0xa05f6900)
#define INT_VBLANK_IN 8
#define AICA_VIDEO_ADDRESS 0xa0702c00
#define AICA_VIDEO (*(volatile Uint32 *)AICA_VIDEO_ADDRESS)
#define AICA_VIDEO_CABLE 0x300
#define CABLE_SHIFT 8

#define VBLANK_PRIORITY 88
#define BUFFER_EXTRA_WORDS 88
#define NOBUF_WORDS 100
#define P1_TO_P2 0x20000000
#define P2_TO_P1 0x8fffffff
#define RENDER_WAIT_COUNT 166000
#define DSP_VIDEO 3
#define NJD_DSP_HEIGHT_EXT 0x40
#define NJD_PALEXT_HEIGHT_MASK 0xe0000
#define PALEXT_HEIGHT_SHIFT 17
#define NJD_PALEXT_HEIGHT_RATIO_1_033 0x00000
#define NJD_PALEXT_HEIGHT_RATIO_1_066 0x20000
#define NJD_PALEXT_HEIGHT_RATIO_1_100 0x40000
#define NJD_PALEXT_HEIGHT_RATIO_1_133 0x60000
#define NJD_PALEXT_HEIGHT_RATIO_1_166 0x80000
#define TILE_SIZE 32.0F
/* the last tile of a 640 by 480 screen, in TILE_SIZE tiles */
#define LAST_TILE_X 19.0F
#define LAST_TILE_Y 14.0F
/* where video memory's 32-bit view starts. FBStartAddr gives a frame
 * buffer's offset in that view */
#define VIEW_32BIT 0xa5000000
#define MICROSECONDS_PER_COUNT 1.28F
#define WORD_BYTES 4
/* fBufferSize gives each list's share of the vertex buffer in percent */
#define PERCENT 100.0F
/* NativeParams lists tile accelerator bank 1 first */
#define NATIVE_BANK_1 0
/* a multilight buffer starts with a matrix of MATRIX_WORDS words */
#define MATRIX_WORDS 16
/* njInitGlobal sets the first LIGHT_WORDS words of each buffer, and gives it
 * LIGHT_COUNT lights */
#define LIGHT_WORDS 48
#define LIGHT_COUNT 3

void njInitGlobal(void);
void njChangeGlobal(void);
void njSetCurrentContext(Int n);
void njInitContext(KMVERTEXCONTEXT *context);
void njExeEORFunction(void);
void G2FifoIsEmpty(Bool *empty);
void njSetVideoModeChange(Uint32 cable);
extern void (*_nj_eor_function2_)(void);
extern Uint32 _nj_frame_addr_0_;
extern Uint32 _nj_frame_addr_1_;
extern Uint32 _nj_start_vertex_op;
extern Uint32 _nj_start_vertex_om;
extern Uint32 _nj_start_vertex_tp;
extern Uint32 _nj_start_vertex_tm;
extern Uint32 _nj_start_vertex_pt;
#ifndef NONMATCHING
extern Float _nj_cnk_simple_multilight_buffer_[MATRIX_WORDS];
#endif
extern Uint32 _nj_current_texture_back_;
extern Uint32 _nj_current_texture_bank_back_;
extern volatile Int _nj_palext_height_ratio_;

char *_nj_copyright = "SEGA Ninja Library";
#ifdef JGR_SELECTOR
char *version = "\nNinja Ver 01100107 Build:Dec 21 1999 12:49:59\n";
Uint32 _nj_version = 0x01100107;
#else
char *version = "\nNinja Ver 01100111 Build:Feb 23 2000 15:29:51\n";
Uint32 _nj_version = 0x01100111;
#endif
char *_nj_mmu = "MMU OFF  ";
volatile Int _nj_blank_count_ = 0;
#define NOBUF_NONE 0
#define NOBUF_OPAQUE 1
#define NOBUF_TRANS 2
Int _nj_vertex_2v_type_ = NOBUF_NONE;
void (*_NJ_GO_TO_LOOP)(void) = (void (*)(void))RAM_P1;
volatile struct sy_g2_dma_regs *_nj_img =
    (volatile struct sy_g2_dma_regs *)G2_DMA_ADDRESS;

static SYCHAIN vsync_handle;
static SYCHAIN blank_handle;
/* the clip rectangle njUserClipping last took, as its first tile and its
 * last. njUserClipping gives it to each list again before it changes the clip
 * mode. it starts as the whole of a 640 by 480 screen */
static NJS_POINT2 last_rect[2] = {{0.0F, 0.0F}, {LAST_TILE_X, LAST_TILE_Y}};

void njSetTextureMemorySize(Uint32 size)
{
    _nj_texture_memory_size = size;
}

void njChangeTextureMemorySize(Uint32 size)
{
    _nj_texture_memory_size = size;
    _nj_SystemConfigStruct_.nTextureMemorySize = _nj_texture_memory_size;
    kmSetSystemConfiguration(&_nj_SystemConfigStruct_);
    _nj_tex_max_free_size = njCalcTexture(NJD_TEXMEM_FREESIZE);
}

void njSetVertexBuffer(Uint32 *buffer, Sint32 size_bytes)
{
    _nj_usr_vertex_buffer_ptr_ = (Uint32 *)((Uint32)buffer | P2);
    _nj_usr_vertex_buffer_size_ = size_bytes;
}

void njSetEORflag(void *arg)
{
    _nj_eor_flag_ = 0;
    _nj_render_flag_ = 1;
    if (_nj_eor_function2_) {
        _nj_eor_function2_();
    }
}

void njSetEOVflag(void *arg)
{
    _nj_eov_flag_ = 0;
}

void njSetERRflag(void *arg)
{
    _nj_fatal_err_callback_ = (Int)arg;
}

void njBlank(void *arg)
{
    if (_nj_render_flag_) {
        syChainDeleteHandler(blank_handle);
    }
    _nj_blank_count_++;
}

/* return when the video chip's line count next comes round to 0. a call made
 * on line 0 first waits for the count to leave it. so it waits a whole
 * frame */
void waitVsync(void)
{
    while (!(SYNC_STATUS & SYNC_LINE)) {
    }
    while (SYNC_STATUS & SYNC_LINE) {
    }
}

void G2FifoIsEmpty(Bool *empty)
{
    *empty = (FIFO_STATUS & FIFO_SH4) ? FALSE : TRUE;
}

void njSetVideoMode(Uint32 cable)
{
    Bool empty;
    Int mask;
    Int i;
    Bool running[SY_G2_DMA_NUM];
    Uint32 value;

    empty = FALSE;
    mask = get_imask();
    set_imask(IMASK_ALL);
    /* @bug a channel whose transfer is under way gets G2_DMA_RESUME before
     * the write to AICA_VIDEO and G2_DMA_SUSPEND after it, so the call leaves
     * the channel suspended. syG2Write suspends a channel before its write and
     * resumes it after */
    for (i = 0; i < SY_G2_DMA_NUM; i++) {
        if (_nj_img[i].start & G2_DMA_START) {
            _nj_img[i].suspend = G2_DMA_RESUME;
            running[i] = TRUE;
        } else {
            running[i] = FALSE;
        }
    }
    while (empty != TRUE) {
        G2FifoIsEmpty(&empty);
    }
    value = AICA_VIDEO;
    value = (value & ~AICA_VIDEO_CABLE) | cable;
    AICA_VIDEO = value;
    for (i = 0; i < SY_G2_DMA_NUM; i++) {
        if (running[i] == TRUE) {
            _nj_img[i].suspend = G2_DMA_SUSPEND;
        }
    }
    set_imask(mask);
}

void njSetVideoModeChange(Uint32 cable)
{
    Uint32 value;

    syG2Read((void *)AICA_VIDEO_ADDRESS, &value, SYE_G2_DATA_WIDTH_32BIT, 1,
             SYE_G2_ADR_MODE_FIX, SYE_G2_ADR_MODE_FIX);
    value = (value & ~AICA_VIDEO_CABLE) | cable;
    syG2Write(&value, (void *)AICA_VIDEO_ADDRESS, SYE_G2_DATA_WIDTH_32BIT, 1,
              SYE_G2_ADR_MODE_FIX, SYE_G2_ADR_MODE_FIX);
}

/* kmSetPALEXTCallback is defined with one parameter. the original's calls
 * pass a second argument, null, which nothing reads */
#ifdef NONMATCHING
KMSTATUS kmSetPALEXTCallback(PKMCALLBACKFUNC callback);
#define set_palext_callback(callback) kmSetPALEXTCallback(callback)
#else
KMSTATUS kmSetPALEXTCallback(PKMCALLBACKFUNC callback, void *argument);
#define set_palext_callback(callback) kmSetPALEXTCallback(callback, NULL)
#endif
KMSTATUS kmfSetNoWaitVSyncAtDisplayModeChange(KMBOOLEAN enabled);
void njStopDisplay(void);

/* what kmSetDisplayMode passes the PAL extension callback. the callback
 * stores its choice among Kamui's five heights in pal_ext_mode */
typedef struct {
    KMINT32 display_mode;
    KMINT32 pal_ext_mode;
} PalExtInfo;

void njPalExtCallbackFunc(void *argument)
{
    ((PalExtInfo *)argument)->pal_ext_mode = _nj_palext_height_ratio_;
}

void njInitSystem(Int mode, Int frame, Int count)
{
    KMVIDEOMODE video;
    KMDISPLAYMODE display;
    SYE_CBL_CABLE cable;
    KMBPPMODE bpp;
    KMBOOLEAN anti_alias;

    _nj_display_mode_ = mode;
    _nj_frame_mode_ = frame;
    _nj_waitvsync_count = count;
    video = mode & DSP_VIDEO;
    display = mode & NJD_DSP_MASK;
    if (mode & NJD_DSP_WIDTH_640) {
        _nj_screen_.w = 640.0F;
        _nj_frame_size_w = 640;
    } else {
        _nj_screen_.w = 320.0F;
        _nj_frame_size_w = 320;
    }
    if (mode & NJD_DSP_HEIGHT_480) {
        _nj_screen_.h = 480.0F;
        _nj_frame_size_h = 480;
    } else {
        _nj_screen_.h = 240.0F;
        _nj_frame_size_h = 240;
    }
    if (video == KM_VGA) {
        waitVsync();
        njSetVideoMode(SYE_CBL_CABLE_VGA << CABLE_SHIFT);
        _nj_screen_.w = 640.0F;
        _nj_frame_size_w = 640;
        _nj_screen_.h = 480.0F;
        _nj_frame_size_h = 480;
    } else {
        cable = syCblCheckCable();
        waitVsync();
        switch (cable) {
        case SYE_CBL_CABLE_RGB:
            njSetVideoMode(SYE_CBL_CABLE_RGB << CABLE_SHIFT);
            break;
        case SYE_CBL_CABLE_VBS:
            njSetVideoMode(SYE_CBL_CABLE_VBS << CABLE_SHIFT);
            break;
        case SYE_CBL_CABLE_RESERVED:
            njSetVideoMode(SYE_CBL_CABLE_RESERVED << CABLE_SHIFT);
            break;
        default:
            njSetVideoMode(SYE_CBL_CABLE_VBS << CABLE_SHIFT);
            break;
        }
    }
    if (mode & NJD_DSP_ANTI) {
        _nj_screen_.w *= 2.0F;
        anti_alias = TRUE;
        if (_nj_screen_.h == 240.0F) {
            _nj_screen_.h = 480.0F;
        }
    } else {
        anti_alias = FALSE;
    }
    /* @bug a frame argument that matches no case leaves bpp uninitialized.
     * the port's default case gives it NJD_FRAMEBUFFER_MODE_RGB565's bpp
     * instead */
    switch (frame) {
#ifdef NONMATCHING
    default:
#endif
    case NJD_FRAMEBUFFER_MODE_RGB565:
        bpp = KM_DSPBPP_RGB565;
        break;
    case NJD_FRAMEBUFFER_MODE_RGB555:
        bpp = KM_DSPBPP_RGB555;
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB1555:
        bpp = KM_DSPBPP_ARGB1555;
        break;
    case NJD_FRAMEBUFFER_MODE_RGB888:
        bpp = KM_DSPBPP_RGB888;
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB8888:
        bpp = KM_DSPBPP_ARGB8888;
        break;
    }
    VIDEO_CONTROL = VIDEO_CONTROL | VIDEO_BLANK;
    INT_STATUS = INT_VBLANK_IN;
    while (!(INT_STATUS & INT_VBLANK_IN)) {
    }
    kmInitDevice(video);
    if (mode & NJD_DSP_HEIGHT_EXT) {
        _nj_palext_height_ratio_ =
            (mode & NJD_PALEXT_HEIGHT_MASK) >> PALEXT_HEIGHT_SHIFT;
        set_palext_callback(njPalExtCallbackFunc);
        if (_nj_frame_size_h == 240) {
            switch (mode & NJD_PALEXT_HEIGHT_MASK) {
            case NJD_PALEXT_HEIGHT_RATIO_1_033:
                _nj_frame_size_h = 248;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_066:
                _nj_frame_size_h = 256;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_100:
                _nj_frame_size_h = 264;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_133:
                _nj_frame_size_h = 272;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_166:
                _nj_frame_size_h = 280;
                break;
            }
        } else {
            switch (mode & NJD_PALEXT_HEIGHT_MASK) {
            case NJD_PALEXT_HEIGHT_RATIO_1_033:
                _nj_frame_size_h = 496;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_066:
                _nj_frame_size_h = 512;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_100:
                _nj_frame_size_h = 528;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_133:
                _nj_frame_size_h = 544;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_166:
                _nj_frame_size_h = 560;
                break;
            }
        }
    }
    kmSetDisplayMode(display, bpp, TRUE, anti_alias);
    _nj_SystemConfigStruct_.dwSize = sizeof(KMSYSTEMCONFIGSTRUCT);
    _nj_SystemConfigStruct_.flags = KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER;
    _nj_ppSurfaceArray[0] = (PKMSURFACEDESC)&_nj_framebuffer_surface0_;
    _nj_ppSurfaceArray[1] = (PKMSURFACEDESC)&_nj_framebuffer_surface1_;
    _nj_SystemConfigStruct_.ppSurfaceDescArray = _nj_ppSurfaceArray;
    _nj_SystemConfigStruct_.nWidth = 0;
    _nj_SystemConfigStruct_.nHeight = 0;
    _nj_SystemConfigStruct_.nTextureMemorySize = _nj_texture_memory_size;
    _nj_vertex_buffer_size_ = 0;
    _nj_SystemConfigStruct_.pBufferDesc = &_nj_vertex_buffer_;
    _nj_SystemConfigStruct_.pVertexBuffer = NULL;
    _nj_SystemConfigStruct_.nVertexBufferSize = 0;
    _nj_SystemConfigStruct_.fBufferSize[KM_OPAQUE_POLYGON] = 0.0F;
    _nj_SystemConfigStruct_.fBufferSize[KM_OPAQUE_MODIFIER] = 0.0F;
    _nj_SystemConfigStruct_.fBufferSize[KM_TRANS_POLYGON] = 0.0F;
    _nj_SystemConfigStruct_.fBufferSize[KM_TRANS_MODIFIER] = 0.0F;
    _nj_SystemConfigStruct_.fBufferSize[KM_PUNCHTHROUGH_POLYGON] = 0.0F;
    _nj_render_flag_ = 0;
    _nj_eor_flag_ = 0;
    _nj_eov_flag_ = 1;
    _nj_fatal_err_callback_ = 0;
    kmSetEORCallback(njSetEORflag, NULL);
    kmSetEndOfVertexCallback(njSetEOVflag, NULL);
    kmfSetFatalErrorCallback(njSetERRflag);
    kmSetWaitVsyncCount(_nj_waitvsync_count);
    njInitGlobal();
    if ((SB_REVISION & BUS_REVISION_MASK) < BUS_REVISION_MIN) {
        njSetBorderColor(BORDER_ORANGE);
        _NJ_GO_TO_LOOP();
    }
}

void njChangeSystem(Int mode, Int frame, Int count)
{
    KMVIDEOMODE video;
    KMDISPLAYMODE display;
    SYE_CBL_CABLE cable;
    KMBPPMODE bpp;
    KMBOOLEAN anti_alias;

    njStopDisplay();
    kmfSetNoWaitVSyncAtDisplayModeChange(TRUE);
    _nj_frame_mode_ = frame;
    _nj_waitvsync_count = count;
    video = mode & DSP_VIDEO;
    display = mode & NJD_DSP_MASK;
    if (mode & NJD_DSP_WIDTH_640) {
        _nj_screen_.w = 640.0F;
        _nj_frame_size_w = 640;
    } else {
        _nj_screen_.w = 320.0F;
        _nj_frame_size_w = 320;
    }
    if (mode & NJD_DSP_HEIGHT_480) {
        _nj_screen_.h = 480.0F;
        _nj_frame_size_h = 480;
    } else {
        _nj_screen_.h = 240.0F;
        _nj_frame_size_h = 240;
    }
    if (video == KM_VGA) {
        njSetVideoMode(SYE_CBL_CABLE_VGA << CABLE_SHIFT);
        _nj_screen_.w = 640.0F;
        _nj_frame_size_w = 640;
        _nj_screen_.h = 480.0F;
        _nj_frame_size_h = 480;
    } else {
        cable = syCblCheckCable();
        switch (cable) {
        case SYE_CBL_CABLE_RGB:
            njSetVideoModeChange(SYE_CBL_CABLE_RGB << CABLE_SHIFT);
            break;
        case SYE_CBL_CABLE_VBS:
            njSetVideoModeChange(SYE_CBL_CABLE_VBS << CABLE_SHIFT);
            break;
        case SYE_CBL_CABLE_RESERVED:
            njSetVideoModeChange(SYE_CBL_CABLE_RESERVED << CABLE_SHIFT);
            break;
        default:
            njSetVideoModeChange(SYE_CBL_CABLE_VBS << CABLE_SHIFT);
            break;
        }
    }
    if (mode & NJD_DSP_ANTI) {
        _nj_screen_.w *= 2.0F;
        anti_alias = TRUE;
        if (_nj_screen_.h == 240.0F) {
            _nj_screen_.h = 480.0F;
        }
    } else {
        anti_alias = FALSE;
    }
    /* @bug bpp can stay uninitialized, as in njInitSystem */
    switch (frame) {
#ifdef NONMATCHING
    default:
#endif
    case NJD_FRAMEBUFFER_MODE_RGB565:
        bpp = KM_DSPBPP_RGB565;
        break;
    case NJD_FRAMEBUFFER_MODE_RGB555:
        bpp = KM_DSPBPP_RGB555;
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB1555:
        bpp = KM_DSPBPP_ARGB1555;
        break;
    case NJD_FRAMEBUFFER_MODE_RGB888:
        bpp = KM_DSPBPP_RGB888;
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB8888:
        bpp = KM_DSPBPP_ARGB8888;
        break;
    }
    _nj_SystemConfigStruct_.nTextureMemorySize = _nj_texture_memory_size;
    if (mode & NJD_DSP_HEIGHT_EXT) {
        _nj_palext_height_ratio_ =
            (mode & NJD_PALEXT_HEIGHT_MASK) >> PALEXT_HEIGHT_SHIFT;
        set_palext_callback(njPalExtCallbackFunc);
        if (_nj_frame_size_h == 240) {
            switch (mode & NJD_PALEXT_HEIGHT_MASK) {
            case NJD_PALEXT_HEIGHT_RATIO_1_033:
                _nj_frame_size_h = 248;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_066:
                _nj_frame_size_h = 256;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_100:
                _nj_frame_size_h = 264;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_133:
                _nj_frame_size_h = 272;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_166:
                _nj_frame_size_h = 280;
                break;
            }
        } else {
            switch (mode & NJD_PALEXT_HEIGHT_MASK) {
            case NJD_PALEXT_HEIGHT_RATIO_1_033:
                _nj_frame_size_h = 496;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_066:
                _nj_frame_size_h = 512;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_100:
                _nj_frame_size_h = 528;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_133:
                _nj_frame_size_h = 544;
                break;
            case NJD_PALEXT_HEIGHT_RATIO_1_166:
                _nj_frame_size_h = 560;
                break;
            }
        }
    }
    kmSetDisplayMode(display, bpp, TRUE, anti_alias);
    kmSetWaitVsyncCount(_nj_waitvsync_count);
    _nj_render_flag_ = 0;
    _nj_eor_flag_ = 0;
    _nj_eov_flag_ = 1;
    _nj_fatal_err_callback_ = 0;
    kmSetEORCallback(njSetEORflag, 0);
    kmSetEndOfVertexCallback(njSetEOVflag, NULL);
    kmfSetFatalErrorCallback(njSetERRflag);
    njChangeGlobal();
    kmfSetNoWaitVSyncAtDisplayModeChange(FALSE);
}

void njInitGlobal(void)
{
    NJS_POINT2 clip[2];
    Int i;

    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_screen_.cx = _nj_screen_.w / 2.0F;
    _nj_screen_.cy = _nj_screen_.h / 2.0F;
    _nj_scr_aspect_x_ = 1.0F;
    _nj_scr_aspect_y_ = 1.0F;
    _nj_screen_.dist = 500.0F;
    _nj_near_clip_ = 1.0F;
    _nj_far_clip_ = 60000.0F;
    _nj_control_3d_flag_ = 0;
    _nj_vsync_count_ = 0;
    _nj_motion_callback_ = NULL;
    clip[0].x = 0.0F;
    clip[0].y = 0.0F;
    clip[1].x = _nj_screen_.w - 1.0F;
    clip[1].y = _nj_screen_.h - 1.0F;
    _nj_2d_clip_[0].x = clip[0].x;
    _nj_2d_clip_[0].y = clip[0].y;
    _nj_2d_clip_[1].x = clip[1].x;
    _nj_2d_clip_[1].y = clip[1].y;
    njLightSystemInit();
    for (i = 0; i < NJD_CONTEXT_MAX; i++) {
        njInitContext(&_nj_context_[i]);
        _nj_ctx_color_mode_[i] = NJD_COLOR_MODE_NORMAL;
    }
    njInitContext(&_nj_background_ctx_);
    _nj_background_ctx_.RenderState = KM_SRCBLENDINGMODE | KM_DSTBLENDINGMODE;
    _nj_background_ctx_.SRCBlendingMode = KM_ONE;
    _nj_background_ctx_.DSTBlendingMode = KM_ZERO;
    kmProcessVertexRenderState(&_nj_background_ctx_);
    kmSetBackGroundRenderState(&_nj_background_ctx_);
    njInitSprite();
    kmSetCullingRegister(0.01F);
    njSetCurrentContext(0);
    /* the first LIGHT_WORDS words of each multilight buffer, from its matrix
     * on. the word after the matrix holds the light count. the count is an
     * integer, so it is stored over its 0.0F once the floats are in */
    {
        Float lights[LIGHT_WORDS] = {
            0.0F, 0.0F, -1.0F, 0.0F, 0.0F,     0.0F, 0.0F, 0.0F,
            0.0F, 0.0F, 0.0F,  0.0F, 0.0F,     0.2F, 0.2F, 0.2F,
            0.0F, 0.0F, 0.0F,  1.0F, 0.0F,     1.0F, 1.0F, 1.0F,
            0.0F, 0.0F, 0.0F,  1.0F, 65535.0F, 1.0F, 1.0F, 1.0F,
            0.0F, 0.0F, 0.0F,  1.0F, 65535.0F, 1.0F, 1.0F, 1.0F,
            0.0F, 0.0F, 0.0F,  1.0F, 65535.0F, 1.0F, 1.0F, 1.0F,
        };

#ifdef NONMATCHING
        __builtin_memcpy(&_nj_cnk_easy_multilight_buffer_, lights,
                         sizeof lights);
        _nj_cnk_easy_multilight_buffer_.count = LIGHT_COUNT;
#else
        /* the original declares the buffer as its matrix alone. so the loop
         * runs on past it, into the four variables njGlobal.c defines next.
         * they run from the light count to the destination */
        for (i = 0; i < LIGHT_WORDS; i++) {
            _nj_cnk_easy_multilight_buffer_[i] = lights[i];
        }
        *(Sint32 *)&_nj_cnk_easy_multilight_buffer_[MATRIX_WORDS] = LIGHT_COUNT;
#endif
    }
    {
        Float lights[LIGHT_WORDS] = {
            0.0F, 0.0F, -1.0F, 0.0F, 0.0F,     0.0F, 0.0F, 0.0F,
            0.0F, 0.0F, 0.0F,  0.0F, 0.0F,     0.2F, 0.2F, 0.2F,
            0.0F, 0.0F, 0.0F,  1.0F, 0.0F,     1.0F, 1.0F, 1.0F,
            0.0F, 0.0F, 0.0F,  1.0F, 65535.0F, 1.0F, 1.0F, 1.0F,
            0.0F, 0.0F, 0.0F,  1.0F, 65535.0F, 1.0F, 1.0F, 1.0F,
            0.0F, 0.0F, 0.0F,  1.0F, 65535.0F, 1.0F, 1.0F, 1.0F,
        };

#ifdef NONMATCHING
        __builtin_memcpy(&_nj_cnk_simple_multilight_buffer_, lights,
                         sizeof lights);
        _nj_cnk_simple_multilight_buffer_.count = LIGHT_COUNT;
#else
        for (i = 0; i < LIGHT_WORDS; i++) {
            _nj_cnk_simple_multilight_buffer_[i] = lights[i];
        }
        *(Sint32 *)&_nj_cnk_simple_multilight_buffer_[MATRIX_WORDS] =
            LIGHT_COUNT;
#endif
    }
    vsync_handle = 0;
}

void njChangeGlobal(void)
{
    NJS_POINT2 clip[2];

    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_screen_.cx = _nj_screen_.w / 2.0F;
    _nj_screen_.cy = _nj_screen_.h / 2.0F;
    clip[0].x = 0.0F;
    clip[0].y = 0.0F;
    clip[1].x = _nj_screen_.w - 1.0F;
    clip[1].y = _nj_screen_.h - 1.0F;
    _nj_2d_clip_[0].x = clip[0].x;
    _nj_2d_clip_[0].y = clip[0].y;
    _nj_2d_clip_[1].x = clip[1].x;
    _nj_2d_clip_[1].y = clip[1].y;
}

void njInitVertexBuffer(Sint32 op, Sint32 om, Sint32 tp, Sint32 tm, Sint32 pt)
{
    Float total;
    Float op_percent;
    Float om_percent;
    Float tp_percent;
    Float tm_percent;
    Float pt_percent;
    Int mask;

    _nj_vertex_2v_type_ = NOBUF_NONE;
    if (op < 0) {
        _nj_SystemConfigStruct_.flags = KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA |
                                        KM_CONFIGFLAG_ENABLE_2V_LATENCY;
        _nj_SystemConfigStruct_.nVbufModel = KM_VERTEXBUFMODEL_NOBUF_OPAQUE;
        op = NOBUF_WORDS;
        _nj_vertex_2v_type_ = NOBUF_OPAQUE;
    } else if (tp < 0) {
        _nj_SystemConfigStruct_.flags = KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA |
                                        KM_CONFIGFLAG_ENABLE_2V_LATENCY;
        _nj_SystemConfigStruct_.nVbufModel = KM_VERTEXBUFMODEL_NOBUF_TRANS;
        tp = NOBUF_WORDS;
        _nj_vertex_2v_type_ = NOBUF_TRANS;
    } else if (pt < 0) {
        _nj_SystemConfigStruct_.flags = KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA |
                                        KM_CONFIGFLAG_ENABLE_2V_LATENCY;
        _nj_SystemConfigStruct_.nVbufModel =
            KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH;
        pt = NOBUF_WORDS;
        _nj_vertex_2v_type_ = NOBUF_TRANS;
    } else {
        _nj_SystemConfigStruct_.flags = KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA;
        _nj_SystemConfigStruct_.nVbufModel = KM_VERTEXBUFMODEL_NORMAL;
    }
    _nj_vertex_buffer_op_ = op;
    _nj_vertex_buffer_om_ = om;
    _nj_vertex_buffer_tp_ = tp;
    _nj_vertex_buffer_tm_ = tm;
    _nj_vertex_buffer_pt_ = pt;
    _nj_vertex_buffer_size_ = op + om + tp + tm + pt;
    if (_nj_usr_vertex_buffer_ptr_ == NULL) {
        if (_nj_SystemConfigStruct_.pVertexBuffer) {
            syFree((void *)((Uint32)_nj_SystemConfigStruct_.pVertexBuffer &
                            P2_TO_P1));
        }
        total = (Float)_nj_vertex_buffer_size_;
        _nj_SystemConfigStruct_.pVertexBuffer =
            (Uint32 *)((Uint32)syMalloc((_nj_vertex_buffer_size_ * WORD_BYTES) +
                                        (BUFFER_EXTRA_WORDS * WORD_BYTES)) |
                       P1_TO_P2);
        _nj_SystemConfigStruct_.nVertexBufferSize =
            _nj_vertex_buffer_size_ + BUFFER_EXTRA_WORDS;
    } else if (_nj_usr_vertex_buffer_size_ >=
               (_nj_vertex_buffer_size_ * WORD_BYTES) +
                   (BUFFER_EXTRA_WORDS * WORD_BYTES)) {
        total = (Float)_nj_vertex_buffer_size_;
        _nj_SystemConfigStruct_.pVertexBuffer = _nj_usr_vertex_buffer_ptr_;
        _nj_SystemConfigStruct_.nVertexBufferSize =
            _nj_vertex_buffer_size_ + BUFFER_EXTRA_WORDS;
    } else {
        total = (Float)_nj_vertex_buffer_size_;
        _nj_SystemConfigStruct_.pVertexBuffer = NULL;
        _nj_SystemConfigStruct_.nVertexBufferSize = 0;
    }
    op_percent = (Float)op * PERCENT / total;
    om_percent = (Float)om * PERCENT / total;
    tp_percent = (Float)tp * PERCENT / total;
    tm_percent = (Float)tm * PERCENT / total;
    pt_percent = (Float)pt * PERCENT / total;
    _nj_SystemConfigStruct_.fBufferSize[KM_OPAQUE_POLYGON] = op_percent;
    _nj_SystemConfigStruct_.fBufferSize[KM_OPAQUE_MODIFIER] = om_percent;
    _nj_SystemConfigStruct_.fBufferSize[KM_TRANS_POLYGON] = tp_percent;
    _nj_SystemConfigStruct_.fBufferSize[KM_TRANS_MODIFIER] = tm_percent;
    _nj_SystemConfigStruct_.fBufferSize[KM_PUNCHTHROUGH_POLYGON] = pt_percent;
    mask = get_imask();
    set_imask(IMASK_ALL);
    waitVsync();
    kmSetSystemConfiguration(&_nj_SystemConfigStruct_);
    set_imask(mask);
    _nj_tex_max_free_size = njCalcTexture(NJD_TEXMEM_FREESIZE);
}

void njSetCurrentContext(Int n)
{
    _nj_current_ctx_ = &_nj_context_[n];
    kmSetVertexRenderState(_nj_current_ctx_);
    _nj_color_mode_ = &_nj_ctx_color_mode_[n];
}

/* every RenderState bit from KM_DEPTHMODE to KM_DSTSELECT, but KM_COLORCLAMP
 * and KM_PALETTEBANK */
#define INIT_RENDER_STATE                                                      \
    (((KM_DSTSELECT << 1) - KM_DEPTHMODE) & ~(KM_COLORCLAMP | KM_PALETTEBANK))

void njInitContext(KMVERTEXCONTEXT *context)
{
    context->RenderState = INIT_RENDER_STATE;
    context->ParamType = KM_POLYGON;
    context->ListType = KM_OPAQUE_POLYGON;
    context->ColorType = KM_FLOATINGCOLOR;
    context->UVFormat = KM_32BITUV;
    context->DepthMode = KM_GREATEREQUAL;
    context->CullingMode = KM_CULLSMALL;
    context->ScreenCoordination = KM_SCREEN;
    context->ShadingMode = KM_NOTEXTUREGOURAUD;
    context->SelectModifier = KM_NOMODIFIER;
    context->bZWriteDisable = FALSE;
    context->SRCBlendingMode = KM_SRCALPHA;
    context->DSTBlendingMode = KM_INVSRCALPHA;
    context->bSRCSel = FALSE;
    context->bDSTSel = FALSE;
    context->FogMode = KM_NOFOG;
    context->bUseSpecular = FALSE;
    context->bUseAlpha = FALSE;
    context->bIgnoreTextureAlpha = FALSE;
    context->FlipUV = KM_NOFLIP;
    context->ClampUV = KM_NOCLAMP;
    context->FilterMode = KM_POINT_SAMPLE;
    context->bSuperSample = FALSE;
    context->MipMapAdjust = KM_MIPMAP_D_ADJUST_1_00;
    context->TextureShadingMode = KM_MODULATE_ALPHA;
    context->pTextureSurfaceDesc = NULL;
    context->bColorClamp = FALSE;
    context->PaletteBank = 0;
    context->fFaceColorAlpha = 1.0F;
    context->fFaceColorRed = 1.0F;
    context->fFaceColorGreen = 1.0F;
    context->fFaceColorBlue = 1.0F;
    context->fOffsetColorAlpha = 1.0F;
    context->fOffsetColorRed = 0.0F;
    context->fOffsetColorGreen = 0.0F;
    context->fOffsetColorBlue = 0.0F;
    kmProcessVertexRenderState(context);
}

void njSetEORFunction(void (*func)(void))
{
    _nj_eor_function_ = func;
}

void njSetEORCallBackFunction(void (*func)(void))
{
    _nj_eor_function2_ = func;
}

void njExeEORFunction(void)
{
    if (_nj_eor_function_) {
        _nj_eor_function_();
    }
}

void njWaitVSync(void)
{
    Uint32 elapsed;
    PKMDWORD *next;

    elapsed = 0;
    _nj_wait_vsync_in_ = syTmrGetCount();
    if (_nj_render_flag_) {
        while (_nj_eor_flag_ && elapsed < RENDER_WAIT_COUNT) {
            elapsed = syTmrDiffCount(_nj_wait_vsync_in_, syTmrGetCount());
            /* @bug elapsed is already a count, and syTmrMicroToCount scales
             * it by 100/128 as if it were microseconds. RENDER_WAIT_COUNT is
             * reached only after 212480 counts, about 272 ms */
            elapsed = syTmrMicroToCount(elapsed);
        }
        if (elapsed < RENDER_WAIT_COUNT) {
            njExeEORFunction();
        }
    }
    _nj_eor_flag_ = 1;
    kmRender();
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_vsync_count_++;
    kmFlipFrameBuffer();
    pdExecPeripheralServer();
    _nj_wait_vsync_out_ = syTmrGetCount();
    next = _nj_vertex_buffer_.pCurrentPtr;
    _nj_start_vertex_op = (Uint32)next[KM_OPAQUE_POLYGON];
    _nj_start_vertex_om = (Uint32)next[KM_OPAQUE_MODIFIER];
    _nj_start_vertex_tp = (Uint32)next[KM_TRANS_POLYGON];
    _nj_start_vertex_tm = (Uint32)next[KM_TRANS_MODIFIER];
    _nj_start_vertex_pt = (Uint32)next[KM_PUNCHTHROUGH_POLYGON];
}

void njRenderStart(void)
{
    _nj_eor_flag_ = 1;
    kmRender();
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
}

#ifdef DREAMCAST
#include <kmistat.h>
static Uint32 flip_blank;
#endif

void njFlipFrameBuffer(void)
{
    PKMDWORD *next;

    _nj_wait_vsync_in_ = syTmrGetCount();
    kmFlipFrameBuffer();
#ifdef DREAMCAST
    flip_blank = kmiIntStatisticData.blanks;
#endif
    _nj_vsync_count_++;
    _nj_wait_vsync_out_ = syTmrGetCount();
    next = _nj_vertex_buffer_.pCurrentPtr;
    _nj_start_vertex_op = (Uint32)next[KM_OPAQUE_POLYGON];
    _nj_start_vertex_om = (Uint32)next[KM_OPAQUE_MODIFIER];
    _nj_start_vertex_tp = (Uint32)next[KM_TRANS_POLYGON];
    _nj_start_vertex_tm = (Uint32)next[KM_TRANS_MODIFIER];
    _nj_start_vertex_pt = (Uint32)next[KM_PUNCHTHROUGH_POLYGON];
}

void njSetVSyncFunction(void (*func)(void))
{
    if (vsync_handle) {
        syChainDeleteHandler(vsync_handle);
        vsync_handle = 0;
    }
    if (func) {
        vsync_handle =
            syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK,
                              (void (*)(void *))func, VBLANK_PRIORITY, NULL);
    }
}

void njSetWaitVSyncFunction(PKMCALLBACKFUNC callback, void *argument)
{
    kmSetWaitVsyncCallback(callback, argument);
}

void njGetKmCallbackFunction(Int index, PKMCALLBACKFUNC *callback,
                             void **argument)
{
    *callback = kmiHardwareResource->callback[index].function;
    *argument = kmiHardwareResource->callback[index].argument;
}

void njGetWaitVSyncFunction(PKMCALLBACKFUNC *callback, void **argument)
{
    njGetKmCallbackFunction(WAIT_VSYNC_CALLBACK, callback, argument);
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    KMVERTEX0 vertex[3];
    PVOID plane[3];

    vertex[0].ParamControlWord = KM_VERTEXPARAM_NORMAL;
    vertex[0].fX = 0.0F;
    vertex[0].fY = 0.0F;
    vertex[0].u.fZ = 0.00001F;
    vertex[0].uBaseRGB.dwPacked = col1;
    vertex[1].ParamControlWord = KM_VERTEXPARAM_NORMAL;
    vertex[1].fX = _nj_screen_.w;
    vertex[1].fY = 0.0F;
    vertex[1].u.fZ = 0.00001F;
    vertex[1].uBaseRGB.dwPacked = col2;
    vertex[2].ParamControlWord = KM_VERTEXPARAM_ENDOFSTRIP;
    vertex[2].fX = 0.0F;
    vertex[2].fY = _nj_screen_.h;
    vertex[2].u.fZ = 0.00001F;
    vertex[2].uBaseRGB.dwPacked = col3;
    plane[0] = &vertex[0];
    plane[1] = &vertex[1];
    plane[2] = &vertex[2];
    kmSetBackGroundPlane(plane, KM_VERTEXTYPE_00, sizeof(KMVERTEX0));
}

Uint32 njVersion(void)
{
    return _nj_version;
}

void njExitSystem(void)
{
    kmDiscardVertexBuffer(&_nj_vertex_buffer_);
    if (_nj_usr_vertex_buffer_ptr_ == NULL) {
        syFree(
            (void *)((Uint32)_nj_SystemConfigStruct_.pVertexBuffer & P2_TO_P1));
    }
}

#define MODE_PCW 0x020000ff
#define MODE_TSP 0x00180000

void njSetColorMode(Uint32 mode)
{
    Uint32 pcw;
    Uint32 isp;
    Uint32 tsp;

    if (*_nj_color_mode_ != mode) {
        pcw = _nj_current_ctx_->GLOBALPARAMBUFFER & ~MODE_PCW;
        isp = _nj_current_ctx_->ISPPARAMBUFFER;
        tsp = _nj_current_ctx_->TSPPARAMBUFFER & ~MODE_TSP;
        pcw |= mode & MODE_PCW;
        tsp |= mode & MODE_TSP;
        _nj_current_ctx_->GLOBALPARAMBUFFER = pcw;
        _nj_current_ctx_->ISPPARAMBUFFER = isp;
        _nj_current_ctx_->TSPPARAMBUFFER = tsp;
        kmSetVertexRenderState(_nj_current_ctx_);
        *_nj_color_mode_ = mode;
    }
}

Uint32 njGetColorMode(void)
{
    return *_nj_color_mode_;
}

void njSetIntensityColor(NJS_ARGB *base, NJS_ARGB *offset)
{
    _nj_current_ctx_->fFaceColorAlpha = base->a;
    _nj_current_ctx_->fFaceColorRed = base->r;
    _nj_current_ctx_->fFaceColorGreen = base->g;
    _nj_current_ctx_->fFaceColorBlue = base->b;
    _nj_current_ctx_->fOffsetColorAlpha = offset->a;
    _nj_current_ctx_->fOffsetColorRed = offset->r;
    _nj_current_ctx_->fOffsetColorGreen = offset->g;
    _nj_current_ctx_->fOffsetColorBlue = offset->b;
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njZBufferMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_DEPTHMODE;
    switch (mode) {
    case TRUE:
        _nj_current_ctx_->DepthMode = KM_GREATEREQUAL;
        break;
    case FALSE:
        _nj_current_ctx_->DepthMode = KM_ALWAYS;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njMipmapAdjust(Int level)
{
    _nj_current_ctx_->RenderState = KM_MIPMAPDADJUST;
    _nj_current_ctx_->MipMapAdjust = level;
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureFilterMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_FILTERMODE;
    switch (mode) {
    case NJD_TEXTUREFILTER_POINT_SAMPLE:
        _nj_current_ctx_->FilterMode = KM_POINT_SAMPLE;
        break;
    case NJD_TEXTUREFILTER_BILINEAR:
        _nj_current_ctx_->FilterMode = KM_BILINEAR;
        break;
    case NJD_TEXTUREFILTER_TRILINEAR:
        _nj_current_ctx_->FilterMode = KM_TRILINEAR_A;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSuperSampleMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_SUPERSAMPLE;
    switch (mode) {
    case TRUE:
        _nj_current_ctx_->bSuperSample = TRUE;
        break;
    case FALSE:
        _nj_current_ctx_->bSuperSample = FALSE;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureClampMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_CLAMPUV;
    switch (mode) {
    case NJD_TEXTURECLAMP_NOCLAMP:
        _nj_current_ctx_->ClampUV = KM_NOCLAMP;
        break;
    case NJD_TEXTURECLAMP_CLAMP_V:
        _nj_current_ctx_->ClampUV = KM_CLAMP_V;
        break;
    case NJD_TEXTURECLAMP_CLAMP_U:
        _nj_current_ctx_->ClampUV = KM_CLAMP_U;
        break;
    case NJD_TEXTURECLAMP_CLAMP_UV:
        _nj_current_ctx_->ClampUV = KM_CLAMP_UV;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureFlipMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_FLIPUV;
    switch (mode) {
    case NJD_TEXTUREFLIP_NOFLIP:
        _nj_current_ctx_->FlipUV = KM_NOFLIP;
        break;
    case NJD_TEXTUREFLIP_FLIP_V:
        _nj_current_ctx_->FlipUV = KM_FLIP_V;
        break;
    case NJD_TEXTUREFLIP_FLIP_U:
        _nj_current_ctx_->FlipUV = KM_FLIP_U;
        break;
    case NJD_TEXTUREFLIP_FLIP_UV:
        _nj_current_ctx_->FlipUV = KM_FLIP_UV;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njPolygonCullingSize(Float size)
{
    kmSetCullingRegister(size);
}

void njPolygonCullingMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_CULLINGMODE;
    switch (mode) {
    case NJD_POLYGON_NOCULLING:
        _nj_current_ctx_->CullingMode = KM_NOCULLING;
        break;
    case NJD_POLYGON_CULLINGSMALL:
        _nj_current_ctx_->CullingMode = KM_CULLSMALL;
        break;
    case NJD_POLYGON_CULLINGACW:
        _nj_current_ctx_->CullingMode = KM_CULLCCW;
        break;
    case NJD_POLYGON_CULLINGCW:
        _nj_current_ctx_->CullingMode = KM_CULLCW;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njColorBlendingMode(Int target, Int mode)
{
    switch (mode) {
    case NJD_COLOR_BLENDING_BOTHINVALPHA:
        mode = KM_BOTHINVSRCALPHA;
        break;
    case NJD_COLOR_BLENDING_BOTHSRCALPHA:
        mode = KM_BOTHSRCALPHA;
        break;
    case NJD_COLOR_BLENDING_DESTALPHA:
        mode = KM_DESTALPHA;
        break;
    case NJD_COLOR_BLENDING_DESTCOLOR:
        mode = KM_DESTCOLOR;
        break;
    case NJD_COLOR_BLENDING_INVDESTALPHA:
        mode = KM_INVDESTALPHA;
        break;
    case NJD_COLOR_BLENDING_INVDESTCOLOR:
        mode = KM_INVDESTCOLOR;
        break;
    case NJD_COLOR_BLENDING_INVSRCALPHA:
        mode = KM_INVSRCALPHA;
        break;
    case NJD_COLOR_BLENDING_INVSRCCOLOR:
        mode = KM_INVSRCCOLOR;
        break;
    case NJD_COLOR_BLENDING_SRCALPHA:
        mode = KM_SRCALPHA;
        break;
    case NJD_COLOR_BLENDING_SRCCOLOR:
        mode = KM_SRCCOLOR;
        break;
    case NJD_COLOR_BLENDING_ONE:
        mode = KM_ONE;
        break;
    case NJD_COLOR_BLENDING_ZERO:
        mode = KM_ZERO;
        break;
    }
    if (target == NJD_SOURCE_COLOR) {
        _nj_current_ctx_->RenderState = KM_SRCBLENDINGMODE;
        _nj_current_ctx_->SRCBlendingMode = mode;
    }
    if (target == NJD_DESTINATION_COLOR) {
        _nj_current_ctx_->RenderState = KM_DSTBLENDINGMODE;
        _nj_current_ctx_->DSTBlendingMode = mode;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSpecularMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_USESPECULAR;
    switch (mode) {
    case TRUE:
        _nj_current_ctx_->bUseSpecular = TRUE;
        break;
    case FALSE:
        _nj_current_ctx_->bUseSpecular = FALSE;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njAlphaMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_USEALPHA;
    switch (mode) {
    case TRUE:
        _nj_current_ctx_->bUseAlpha = TRUE;
        break;
    case FALSE:
        _nj_current_ctx_->bUseAlpha = FALSE;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njIgnoreTextureAlphaMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_IGNORETEXTUREALPHA;
    switch (mode) {
    case TRUE:
        _nj_current_ctx_->bIgnoreTextureAlpha = TRUE;
        break;
    case FALSE:
        _nj_current_ctx_->bIgnoreTextureAlpha = FALSE;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureShadingMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_TEXTURESHADINGMODE;
    switch (mode) {
    case NJD_TEX_SHADING_MODE_DECAL:
        _nj_current_ctx_->TextureShadingMode = KM_DECAL;
        break;
    case NJD_TEX_SHADING_MODE_MODULATE:
        _nj_current_ctx_->TextureShadingMode = KM_MODULATE;
        break;
    case NJD_TEX_SHADING_MODE_DECALALPHA:
        _nj_current_ctx_->TextureShadingMode = KM_DECAL_ALPHA;
        break;
    case NJD_TEX_SHADING_MODE_MODULATEALPHA:
        _nj_current_ctx_->TextureShadingMode = KM_MODULATE_ALPHA;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSetCheapShadowMode(Int mode)
{
    kmSetCheapShadowMode(mode);
}

void njUserClipping(Int mode, NJS_POINT2 *p)
{
    Uint32 *vertex;

    /* an unbuffered list gets a polygon header with no vertices before the
     * clip rectangles */
    if (_nj_vertex_2v_type_ == NOBUF_OPAQUE) {
        njGetkmPointer();
        njSetkmColorMode(NJD_COLOR_MODE_NORMAL);
        vertex = njStartVertexNonTexOpaque();
        njEndVertex(vertex);
        njSetkmPointer();
    } else if (_nj_vertex_2v_type_ == NOBUF_TRANS) {
        njGetkmPointer();
        njSetkmColorMode(NJD_COLOR_MODE_NORMAL_TRANS);
        vertex = njStartVertexNonTexTrans();
        njEndVertex(vertex);
        njSetkmPointer();
    }
    if (_nj_vertex_buffer_op_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_OPAQUE_POLYGON,
                          last_rect[0].x, last_rect[0].y, last_rect[1].x,
                          last_rect[1].y);
    }
    if (_nj_vertex_buffer_om_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_OPAQUE_MODIFIER,
                          last_rect[0].x, last_rect[0].y, last_rect[1].x,
                          last_rect[1].y);
    }
    if (_nj_vertex_buffer_tp_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_TRANS_POLYGON, last_rect[0].x,
                          last_rect[0].y, last_rect[1].x, last_rect[1].y);
    }
    if (_nj_vertex_buffer_tm_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_TRANS_MODIFIER,
                          last_rect[0].x, last_rect[0].y, last_rect[1].x,
                          last_rect[1].y);
    }
    if (_nj_vertex_buffer_pt_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_PUNCHTHROUGH_POLYGON,
                          last_rect[0].x, last_rect[0].y, last_rect[1].x,
                          last_rect[1].y);
    }
    _nj_current_ctx_->RenderState = KM_USERCLIPMODE;
    _nj_current_ctx_->UserClipMode = mode;
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
    if (_nj_vertex_buffer_op_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_OPAQUE_POLYGON, p[0].x,
                          p[0].y, p[1].x, p[1].y);
    }
    if (_nj_vertex_buffer_om_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_OPAQUE_MODIFIER, p[0].x,
                          p[0].y, p[1].x, p[1].y);
    }
    if (_nj_vertex_buffer_tp_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_TRANS_POLYGON, p[0].x, p[0].y,
                          p[1].x, p[1].y);
    }
    if (_nj_vertex_buffer_tm_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_TRANS_MODIFIER, p[0].x,
                          p[0].y, p[1].x, p[1].y);
    }
    if (_nj_vertex_buffer_pt_) {
        kmSetUserClipping(&_nj_vertex_buffer_, KM_PUNCHTHROUGH_POLYGON, p[0].x,
                          p[0].y, p[1].x, p[1].y);
    }
    last_rect[0] = p[0];
    last_rect[1] = p[1];
    if (mode == NJD_CLIP_INSIDE) {
        _nj_2d_clip_[0].x = p[0].x * TILE_SIZE;
        _nj_2d_clip_[0].y = p[0].y * TILE_SIZE;
        _nj_2d_clip_[1].x = (p[1].x * TILE_SIZE) + (TILE_SIZE - 1.0F);
        _nj_2d_clip_[1].y = (p[1].y * TILE_SIZE) + (TILE_SIZE - 1.0F);
    } else {
        _nj_2d_clip_[0].x = 0.0F;
        _nj_2d_clip_[0].y = 0.0F;
        _nj_2d_clip_[1].x = _nj_screen_.w - 1.0F;
        _nj_2d_clip_[1].y = _nj_screen_.h - 1.0F;
    }
}

/* attr takes the vertex context alone. the current texture and bank go to one
 * pair of globals instead. so njSetSystemAttr restores them from the last
 * njGetSystemAttr, not from the attr it is passed */
void njGetSystemAttr(NJS_SYS_ATTR *attr)
{
    njMemCopy(attr, _nj_current_ctx_, sizeof(KMVERTEXCONTEXT));
    _nj_current_texture_back_ = _nj_current_texture;
    _nj_current_texture_bank_back_ = _nj_current_texture_bank;
}

void njSetSystemAttr(NJS_SYS_ATTR *attr)
{
    njMemCopy(_nj_current_ctx_, attr, sizeof(KMVERTEXCONTEXT));
    kmSetVertexRenderState(_nj_current_ctx_);
    _nj_current_texture = _nj_current_texture_back_;
    _nj_current_texture_bank = _nj_current_texture_bank_back_;
}

void njStopDisplay(void)
{
    kmStopDisplayFrameBuffer();
}

void njColorClampMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_COLORCLAMP;
    switch (mode) {
    case TRUE:
        _nj_current_ctx_->bColorClamp = TRUE;
        break;
    case FALSE:
        _nj_current_ctx_->bColorClamp = FALSE;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSetColorClamp(Uint32 max, Uint32 min)
{
    KMPACKEDARGB high;
    KMPACKEDARGB low;

    high.dwPacked = max;
    low.dwPacked = min;
    kmSetColorClampValue(high, low);
}

void njAdjustDisplay(Sint32 x, Sint32 y)
{
    kmAdjustDisplayCenter(x, y);
}

void njSetBorderColor(Uint32 color)
{
    kmSetBorderColor(*(KMPACKEDARGB *)&color);
}

void njGetSystemInfo(NJS_SYSTEMINFO *info)
{
    KMISYSTEMMETRICS metrics;

    kmfGetInternalSystemMetrics(&metrics);
    info->NativeLimit = metrics.NativeParams[NATIVE_BANK_1].NativeITPLimit;
    info->NativeCurrent =
        metrics.NativeParams[NATIVE_BANK_1].NativeLastITPCurrent;
    if (info->NativePeak < info->NativeCurrent) {
        info->NativePeak =
            metrics.NativeParams[NATIVE_BANK_1].NativeLastITPCurrent;
    }
    njMemCopy(info->InternalVertexBufSize, metrics.InternalVertexBufSize,
              sizeof(info->InternalVertexBufSize));
    njMemCopy(info->MaxVertexBufSize, metrics.MaxVertexBufSize,
              sizeof(info->MaxVertexBufSize));
    info->LastTATime =
        (Uint32)((Float)metrics.LastTATime * MICROSECONDS_PER_COUNT);
    info->LastRenderTime =
        (Uint32)((Float)metrics.LastRenderTime * MICROSECONDS_PER_COUNT);
    _nj_frame_addr_0_ = metrics.FBParams.FBStartAddr[0] | VIEW_32BIT;
    _nj_frame_addr_1_ = metrics.FBParams.FBStartAddr[1] | VIEW_32BIT;
    info->CurrentVertexBufSize[KM_OPAQUE_POLYGON] =
        (Uint32)_nj_vertex_buffer_.pCurrentPtr[KM_OPAQUE_POLYGON] -
        _nj_start_vertex_op;
    info->CurrentVertexBufSize[KM_OPAQUE_MODIFIER] =
        (Uint32)_nj_vertex_buffer_.pCurrentPtr[KM_OPAQUE_MODIFIER] -
        _nj_start_vertex_om;
    info->CurrentVertexBufSize[KM_TRANS_POLYGON] =
        (Uint32)_nj_vertex_buffer_.pCurrentPtr[KM_TRANS_POLYGON] -
        _nj_start_vertex_tp;
    info->CurrentVertexBufSize[KM_TRANS_MODIFIER] =
        (Uint32)_nj_vertex_buffer_.pCurrentPtr[KM_TRANS_MODIFIER] -
        _nj_start_vertex_tm;
    info->CurrentVertexBufSize[KM_PUNCHTHROUGH_POLYGON] =
        (Uint32)_nj_vertex_buffer_.pCurrentPtr[KM_PUNCHTHROUGH_POLYGON] -
        _nj_start_vertex_pt;
}

void njSetWaitVsyncCount(Int count)
{
#ifdef DREAMCAST
    /* kmSetWaitVsyncCount's count takes effect only once the wait under way
     * runs out. so the Dreamcast port also resets the wait under way. it ends
     * count blanks after njFlipFrameBuffer's last flip, or at the next blank
     * once that many have passed. count_down ends a wait at the blank that
     * takes vsync_remaining below 0. so vsync_remaining is 1 less than the
     * blanks left. a changed count first clears a retry pending under the old
     * one. interrupts stay masked so that no blank is counted in between */
    Int mask = get_imask();
    set_imask(IMASK_ALL);
    if (_nj_waitvsync_count != count) {
        kmiClearVsyncRetry();
    }
#endif
    _nj_waitvsync_count = count;
    kmSetWaitVsyncCount(count);
#ifdef DREAMCAST
    Uint32 elapsed = kmiIntStatisticData.blanks - flip_blank;
    kmiDeviceExtension.vsync_remaining =
        elapsed < (Uint32)count ? (Uint32)count - elapsed - 1 : 0;
    set_imask(mask);
#endif
}
