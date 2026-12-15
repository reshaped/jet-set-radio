/* Kamui, the graphics library Ninja draws with: the calls a program makes, then
 * Kamui's internals */
#ifndef KAMUI_H
#define KAMUI_H

typedef unsigned int KMSTATUS;
typedef unsigned char KMBYTE;
typedef unsigned short KMWORD;
typedef int KMINT32;
typedef int KMBOOLEAN;
typedef unsigned int KMUINT32;
typedef KMUINT32 *PKMUINT32;
typedef KMINT32 *PKMINT32;
typedef unsigned long KMDWORD;
typedef KMDWORD *PKMDWORD;
typedef float KMFLOAT;
typedef KMFLOAT *PKMFLOAT;
typedef unsigned int KMTEXTURETYPE;
typedef void *PVOID;
typedef void *PKMVOID;

#define KMSTATUS_SUCCESS 0
#define KMSTATUS_INVALID_DISPLAY_MODE 1
#define KMSTATUS_INVALID_VIDEO_MODE 2
#define KMSTATUS_NOT_ENOUGH_MEMORY 3
#define KMSTATUS_INVALID_TEXTURE_TYPE 4
#define KMSTATUS_INVALID_ADDRESS 7
#define KMSTATUS_HARDWARE_NOT_PRESENTED 8
#define KMSTATUS_INVALID_VERTEX_TYPE 10
#define KMSTATUS_INVALID_LIST_TYPE 11
#define KMSTATUS_INVALID_BLOCKNUMBER 12
#define KMSTATUS_LAST_LIST_UNDER_DMA 13
#define KMSTATUS_INVALID_SURFACE 14
#define KMSTATUS_INVALID_SURFACE_TYPE 15
#define KMSTATUS_INVALID_SURFACE_SIZE 16
#define KMSTATUS_NOT_FINISH_DMA 17
/* kmAdjustDisplayCenter's result for a refused move, under KAMUI_111 */
#define KMSTATUS_OUT_OF_RANGE 18
#define KMSTATUS_NOT_IMPLEMENTED 120
#define KMSTATUS_INVALID_PARAMETER 0xdddd

/* a color packed in one word, blue in the low byte */
typedef union _tagKMPACKEDARGB {
    KMDWORD dwPacked;
    struct {
        KMBYTE bBlue;
        KMBYTE bGreen;
        KMBYTE bRed;
        KMBYTE bAlpha;
    } byte;
} KMPACKEDARGB;

typedef void (*PKMCALLBACKFUNC)(void *pArgs);

/* a surface in video memory: a frame buffer or a texture. Ninja passes an
 * NJS_TEXSURFACE as one, since the two lay out the same ten fields */
typedef struct tagKMSURFACEDESC {
    KMDWORD SurfaceType;
    KMDWORD BitDepth;
    KMDWORD PixelFormat;
    union {
        KMDWORD USize;
        KMDWORD Width;
    } u0;
    union {
        KMDWORD VSize;
        KMDWORD Height;
    } u1;
    union {
        KMDWORD dwTextureSize;
        KMDWORD dwFrameBufferSize;
    } uSize;
    KMDWORD fSurfaceFlags;
    /* the surface's offset in video memory, not a CPU address. video memory has
     * two views. in the 64-bit view, its two halves alternate a long at a time.
     * in the 32-bit view, each half is contiguous. the texture allocators store
     * the offset in the 64-bit view. the frame buffer allocators store it in
     * the 32-bit view */
    PKMDWORD pSurface;
    PKMDWORD pVirtual;
    PKMDWORD pPhysical;
} KMSURFACEDESC, *PKMSURFACEDESC;
/* fSurfaceFlags bits */
#define KM_SURFACEFLAGS_MIPMAPED 0x001
#define KM_SURFACEFLAGS_TWIDDLED 0x004
#define KM_SURFACEFLAGS_VQ 0x008
#define KM_SURFACEFLAGS_STRIDE 0x010
#define KM_SURFACEFLAGS_PALETTIZED 0x020
/* BitDepth values: the bytes in a pixel, less one. a palettized texture's is
 * the bytes in a palette entry, less one */
#define KMI_BITDEPTH_16 1
#define KMI_BITDEPTH_24 2
#define KMI_BITDEPTH_32 3
/* SurfaceType values. a small VQ texture shares a page of video memory with
 * others of its shape */
#define KM_SURFACETYPE_FRAMEBUFFER 1
#define KM_SURFACETYPE_TEXTURE 2
#define KM_SURFACETYPE_SMALLVQ_TEXTURE 3
/* the bits of SurfaceType that hold its value. Ninja keeps a texture's
 * NJD_TEXFMT_ format in the bits above them */
#define SURFACE_TYPE_BITS 0xffff

/* the modes of the polygons that follow, from which Kamui makes their header.
 * RenderState marks each field the program has set. kmProcessVertexRenderState
 * computes the header's four words from the marked fields */
typedef struct tagKMVERTEXCONTEXT {
    KMDWORD RenderState;
    KMINT32 ParamType;
    KMINT32 ListType;
    KMINT32 ColorType;
    KMINT32 UVFormat;
    KMINT32 DepthMode;
    KMINT32 CullingMode;
    KMINT32 ScreenCoordination;
    KMINT32 ShadingMode;
    KMINT32 SelectModifier;
    KMBOOLEAN bZWriteDisable;
    KMINT32 SRCBlendingMode;
    KMINT32 DSTBlendingMode;
    KMBOOLEAN bSRCSel;
    KMBOOLEAN bDSTSel;
    KMINT32 FogMode;
    KMBOOLEAN bUseSpecular;
    KMBOOLEAN bUseAlpha;
    KMBOOLEAN bIgnoreTextureAlpha;
    KMINT32 ClampUV;
    KMINT32 FlipUV;
    KMINT32 FilterMode;
    KMBOOLEAN bSuperSample;
    KMDWORD MipMapAdjust;
    KMINT32 TextureShadingMode;
    KMBOOLEAN bColorClamp;
    KMDWORD PaletteBank;
    PKMSURFACEDESC pTextureSurfaceDesc;
    KMFLOAT fFaceColorAlpha;
    KMFLOAT fFaceColorRed;
    KMFLOAT fFaceColorGreen;
    KMFLOAT fFaceColorBlue;
    KMFLOAT fOffsetColorAlpha;
    KMFLOAT fOffsetColorRed;
    KMFLOAT fOffsetColorGreen;
    KMFLOAT fOffsetColorBlue;
    /* the header's four words, which kmProcessVertexRenderState computes: the
     * control word, then the ISP, TSP and texture words */
    KMDWORD GLOBALPARAMBUFFER;
    KMDWORD ISPPARAMBUFFER;
    KMDWORD TSPPARAMBUFFER;
    KMDWORD TexturePARAMBUFFER;
    KMDWORD ModifierInstruction;
    KMFLOAT fBoundingBoxXmin;
    KMFLOAT fBoundingBoxYmin;
    KMFLOAT fBoundingBoxXmax;
    KMFLOAT fBoundingBoxYmax;
    KMBOOLEAN bDCalcExact;
    KMINT32 StripLength;
    KMINT32 UserClipMode;
} KMVERTEXCONTEXT, *PKMVERTEXCONTEXT, **PPKMVERTEXCONTEXT;

/* RenderState's bits. a set bit has kmProcessVertexRenderState take its field
 * into the header. kmProcessVertexRenderState tests neither
 * KM_SCREENCOORDINATION nor KM_PALETTEBANK */
#define KM_DEPTHMODE 0x00000001
#define KM_CULLINGMODE 0x00000002
#define KM_SCREENCOORDINATION 0x00000004
#define KM_SHADINGMODE 0x00000008
#define KM_MODIFIER 0x00000010
#define KM_ZWRITEDISABLE 0x00000020
#define KM_SRCBLENDINGMODE 0x00000040
#define KM_DSTBLENDINGMODE 0x00000080
#define KM_FOGMODE 0x00000100
#define KM_USESPECULAR 0x00000200
#define KM_USEALPHA 0x00000400
#define KM_IGNORETEXTUREALPHA 0x00000800
#define KM_CLAMPUV 0x00001000
#define KM_FLIPUV 0x00002000
#define KM_FILTERMODE 0x00004000
#define KM_SUPERSAMPLE 0x00008000
#define KM_MIPMAPDADJUST 0x00010000
#define KM_TEXTURESHADINGMODE 0x00020000
#define KM_COLORCLAMP 0x00040000
#define KM_PALETTEBANK 0x00080000
#define KM_PARAMTYPE 0x00100000
#define KM_LISTTYPE 0x00200000
#define KM_COLORTYPE 0x00400000
#define KM_UVFORMAT 0x00800000
#define KM_SRCSELECT 0x01000000
#define KM_DSTSELECT 0x02000000
#define KM_DCALCEXACT 0x04000000
#define KM_STRIPLENGTH 0x08000000
#define KM_USERCLIPMODE 0x10000000
/* ParamType values */
#define KM_POLYGON 0
#define KM_MODIFIERVOLUME 1
#define KM_SPRITE 2
/* ListType values */
#define KM_OPAQUE_POLYGON 0
#define KM_OPAQUE_MODIFIER 1
#define KM_TRANS_POLYGON 2
#define KM_TRANS_MODIFIER 3
#define KM_PUNCHTHROUGH_POLYGON 4
/* the ListType values' count: a frame's lists */
#define KMI_LISTS 5
/* ColorType values */
#define KM_PACKEDCOLOR 0
#define KM_FLOATINGCOLOR 1
#define KM_INTENSITY_PREV_FACE_COL 3
/* UVFormat values: u and v as two floats, or packed into one word at 16 bits
 * each */
#define KM_32BITUV 0
#define KM_16BITUV 1
/* DepthMode values */
#define KM_GREATER 4
#define KM_GREATEREQUAL 6
#define KM_ALWAYS 7
/* CullingMode values */
#define KM_NOCULLING 0
#define KM_CULLSMALL 1
#define KM_CULLCCW 2
#define KM_CULLCW 3
/* ScreenCoordination values */
#define KM_SCREEN 0
/* ShadingMode values */
#define KM_NOTEXTUREFLAT 0
#define KM_NOTEXTUREGOURAUD 1
#define KM_TEXTUREFLAT 2
#define KM_TEXTUREGOURAUD 3
/* SelectModifier values */
#define KM_NOMODIFIER 0
/* SRCBlendingMode and DSTBlendingMode values. KM_BOTHSRCALPHA and
 * KM_BOTHINVSRCALPHA each set both factors, from either field. KM_BOTHSRCALPHA
 * gives the source the source alpha, and the destination its inverse.
 * KM_BOTHINVSRCALPHA gives the source the inverse, and the destination the
 * source alpha */
#define KM_BOTHINVSRCALPHA 0
#define KM_BOTHSRCALPHA 1
#define KM_DESTALPHA 2
#define KM_DESTCOLOR 3
#define KM_INVDESTALPHA 4
#define KM_INVDESTCOLOR 5
#define KM_INVSRCALPHA 6
#define KM_INVSRCCOLOR 7
#define KM_SRCALPHA 8
#define KM_SRCCOLOR 9
#define KM_ONE 10
#define KM_ZERO 11
/* FogMode values */
#define KM_FOGTABLE 0
#define KM_NOFOG 2
#define KM_FOGTABLE_2 3
/* ClampUV values */
#define KM_NOCLAMP 0
#define KM_CLAMP_V 1
#define KM_CLAMP_U 2
#define KM_CLAMP_UV 3
/* FlipUV values */
#define KM_NOFLIP 0
#define KM_FLIP_V 1
#define KM_FLIP_U 2
#define KM_FLIP_UV 3
/* FilterMode values. KM_TRILINEAR_A and KM_TRILINEAR_B are a trilinear
 * filter's two passes */
#define KM_POINT_SAMPLE 0
#define KM_TRILINEAR_A 1
#define KM_BILINEAR 2
#define KM_TRILINEAR_B 3
/* MipMapAdjust values */
#define KM_MIPMAP_D_ADJUST_1_00 0x00000004
/* TextureShadingMode values */
#define KM_DECAL 0
#define KM_MODULATE 1
#define KM_DECAL_ALPHA 2
#define KM_MODULATE_ALPHA 3
/* ModifierInstruction values, in the bits a modifier volume header's
 * instruction word holds them. only a volume's last polygon takes one that
 * isn't 0 */
#define KM_MODIFIER_NORMAL_POLY 0
#define KM_MODIFIER_INCLUDE_FIRST_POLY KM_MODIFIER_NORMAL_POLY
#define KM_MODIFIER_EXCLUDE_FIRST_POLY KM_MODIFIER_NORMAL_POLY
#define KM_MODIFIER_INCLUDE_LAST_POLY (1 << 29)
#define KM_MODIFIER_EXCLUDE_LAST_POLY (2 << 29)
/* UserClipMode values */
#define KM_USERCLIP_RESERVE 1

/* palette color formats, for kmSetPaletteMode */
#define KM_PALETTE_16BPP_ARGB1555 0
#define KM_PALETTE_16BPP_RGB565 1
#define KM_PALETTE_16BPP_ARGB4444 2
#define KM_PALETTE_32BPP_ARGB8888 3

/* the list the vertex buffer is writing, and the bank it writes it in */
typedef struct _tagKMCURRENTLISTSTATE {
    KMDWORD ListType;
    KMDWORD GlobalParamSize; /* bytes in each polygon's global parameter */
    KMDWORD Reserved0; /* the VertexType of the last kmSetVertex call */
    KMDWORD VertexBank;
} KMCURRENTLISTSTATE, *PKMCURRENTLISTSTATE;

/* a vertex buffer's descriptor, 32 bytes */
typedef struct _tagKMVERTEXBUFFDESC {
    PKMDWORD *pCurrentPtr; /* each list's write pointer, by ListType */
    PKMDWORD pGlobalParam; /* the next strip's global parameter */
    PKMCURRENTLISTSTATE pCurrentListState;
    PKMDWORD **ppBuffer; /* each bank's list bases, by ListType */
    KMDWORD fActiveList; /* a bit for each list in use, by ListType */
    KMDWORD Reserved1;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
} KMVERTEXBUFFDESC, *PKMVERTEXBUFFDESC;

/* end this frame's lists, then start the lists over in the vertex buffer's
 * other bank. Kamui writes each frame's lists into one of four frame slots,
 * the write slot. kmRender records each list's start and size there. a list
 * in use gets an end-of-list word, and a list not in use gets size 0.
 * kmiIntStatisticData.list_max keeps each list's largest size.
 *
 * under KM_LATENCYMODEL_2V, a KM_VERTEXBUFMODEL_NOBUF_ model sends one list
 * straight to the tile accelerator: vertex_buffer_list, the model's ListType.
 * kmRender neither ends nor sizes that list. it sends the list's header
 * through the store queues if the list is empty. any other 2V model first
 * calls kmQueryFinishFlushVertexBuffer, and ignores the result.
 *
 * on a chip with KMI_CAP_DUMMY_OPAQUE, kmRender first writes kmiDummyOpaque
 * into the opaque list. it does so only while presort is set and both
 * opaque_opb and translucent_opb are nonzero.
 *
 * a list larger than its list_limit is fatal. kmRender cuts each list in use
 * back to its header, then calls kmiFatalErrorEntry(KMI_FATAL_LIST_LIMIT). it
 * returns KMSTATUS_SUCCESS */
KMSTATUS kmRender(void);
/* hand the write slot's lists on, and wait for the interrupt handler to move
 * the slots. the next slot then becomes the write slot. under
 * KM_LATENCYMODEL_3V, the handler sends the lists at a vertical blank. under
 * KM_LATENCYMODEL_2V, kmFlipFrameBuffer queues their DMA itself, starting with
 * vertex_buffer_list. a KM_VERTEXBUFMODEL_NOBUF_ model has sent that list
 * already, so only its end-of-list word goes. after kmRenderDirect, the call
 * sends no list.
 *
 * the wait runs the wait-vsync callback while flip_pending is set. once
 * vsync_count passes vertex_timeout + render_timeout + 1, the call clears
 * vsync_count and render_busy, and waits again. once that second wait passes
 * 20 vertical blanks, the call ends in
 * kmiFatalErrorEntry(KMI_FATAL_FLIP_TIMEOUT).
 *
 * under KM_LATENCYMODEL_2V or after kmRenderDirect, it then resets the tile
 * accelerator for the new slot's bank. after kmRenderDirect, it also gives
 * ta_slot the new slot and sets slots_held. it returns KMSTATUS_SUCCESS */
KMSTATUS kmFlipFrameBuffer(void);
/* register callback for one event, with the argument it is called with.
 * argument must stay valid while the callback is registered. a null callback
 * restores the event's default, and leaves the argument registered before.
 * every default does nothing but the fatal error's. that one sets the border
 * color by the error code and never returns. each of these calls returns
 * KMSTATUS_SUCCESS.
 *
 * kmfSetFatalErrorCallback's callback gets kmiFatalErrorEntry's code as its
 * argument. kmInitDevice enables the vertical and horizontal blank interrupts.
 * kmSetVSyncCallback and kmSetHSyncCallback leave both enabled */
KMSTATUS kmSetEORCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetTexOverflowCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetStripOverRunCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetEndOfVertexCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetEndOfYUVCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmSetWaitVsyncCallback(PKMCALLBACKFUNC callback, void *argument);
KMSTATUS kmfSetFatalErrorCallback(PKMCALLBACKFUNC callback);
/* kmSetHSyncLine sets the line that raises the horizontal blank interrupt.
 * kmGetCurrentScanline stores the line the display is on in *line. both count
 * lines from the top of the picture, and both return KMSTATUS_SUCCESS.
 *
 * kmSetHSyncLine halves line in a 480-line mode other than VGA. it then adds
 * origin_y1 + offset_y, the line where the first field's picture starts. a sum
 * below 0 has the field's line count added to it once. the sum is then clamped
 * from 0 to that count. the count is sync_load's high half, halved when the
 * screen is sent as two fields */
KMSTATUS kmSetHSyncLine(KMINT32 line);
KMSTATUS kmGetCurrentScanline(KMINT32 *line);
KMSTATUS kmSetBorderColor(KMPACKEDARGB color);
/* compute the context's four header words from the fields its RenderState
 * marks. whatever RenderState marks, a textured context with a surface takes
 * the surface's size, format and address. for a palettized surface, it also
 * takes PaletteBank. every call writes the control word's group bit, strip
 * length, shadow bit and volumes bit. a context without KM_STRIPLENGTH takes
 * kmSetStripLength's length. every call also clears each bit of the control and
 * ISP words that belongs to no field. it returns KMSTATUS_SUCCESS */
KMSTATUS kmProcessVertexRenderState(PKMVERTEXCONTEXT pVertexContext);
/* make the context's four header words, colors and ModifierInstruction the
 * current header. then build the global parameter from that header. an opaque
 * list's header always blends source one with destination zero, whatever the
 * context's TSP word holds. it returns KMSTATUS_SUCCESS */
KMSTATUS kmSetVertexRenderState(PKMVERTEXCONTEXT pVertexContext);
/* make the context's TSP word, texture word and face color the current header's
 * second volume. polygons that a modifier volume touches draw with it. then
 * rebuild the global parameter from the whole header, as kmSetVertexRenderState
 * does. kmSetModifierRenderState returns KMSTATUS_SUCCESS */
KMSTATUS kmSetModifierRenderState(PKMVERTEXCONTEXT pVertexContext);
/* set the strip length of a context that does not set its own */
KMSTATUS kmSetStripLength(KMINT32 StripLength);
/* turn cheap shadows on at an intensity from 0 to 255, or off for a negative
 * one */
KMSTATUS kmSetCheapShadowMode(KMINT32 nIntensity);
/* change one mode of the current polygon header and of the global parameter
 * built from it. kmChangeContextColorType changes only the two control words.
 * the global parameter retains the old color type's layout, and
 * kmiCurrentListState.GlobalParamSize remains unchanged.
 * kmChangeContextPaletteBank changes nothing unless the header's texture is
 * palettized */
KMSTATUS kmChangeContextColorType(KMINT32 Color);
KMSTATUS kmChangeContextDepthMode(KMINT32 DepthMode);
KMSTATUS kmChangeContextCullingMode(KMINT32 CullingMode);
KMSTATUS kmChangeContextZWriteDisable(KMBOOLEAN fZWriteDisable);
KMSTATUS kmChangeContextSRCBlendMode(KMINT32 SRCBlend);
KMSTATUS kmChangeContextDSTBlendMode(KMINT32 DSTBlend);
KMSTATUS kmChangeContextFogMode(KMINT32 FogMode);
KMSTATUS kmChangeContextFlipUV(KMINT32 FlipMode);
KMSTATUS kmChangeContextClampUV(KMINT32 ClampMode);
KMSTATUS kmChangeContextFilterMode(KMINT32 FilterMode);
KMSTATUS kmChangeContextSuperSample(KMBOOLEAN fEnable);
KMSTATUS kmChangeContextTextureShadingMode(KMINT32 TexShadingmode);
KMSTATUS kmChangeContextColorClamp(KMBOOLEAN fColorClamp);
KMSTATUS kmChangeContextPaletteBank(KMDWORD Bank);
KMSTATUS kmChangeContextStripLength(KMINT32 StripLength);
KMSTATUS kmChangeContextUserClipMode(KMINT32 UserClipMode);
/* set the palettes' color format to Palettemode, a KM_PALETTE_ value. it
 * returns KMSTATUS_SUCCESS, even for any other value, which leaves the format
 * as it was */
KMSTATUS kmSetPaletteMode(KMINT32 Palettemode);
/* allocate a texture and describe it in pSurfaceDesc. kmiFBGarbageCollect
 * updates the descriptor where it lies, so it must stay there, writable, until
 * the texture is freed.
 *
 * each side must be a power of two from 8 through 1024. only a rectangle,
 * stride, twiddled rectangle or unmipmapped palette texture may have unequal
 * sides. nTextureType's low byte must be KM_TEXTURE_ARGB1555 through
 * KM_TEXTURE_BUMP, except for a palette texture. a small VQ texture's sides
 * must be 8, 16, 32 or 64, which kmCreateTextureSurface does not check.
 *
 * it returns KMSTATUS_INVALID_TEXTURE_TYPE for any other size or format. when
 * no memory is left, it returns KMSTATUS_NOT_ENOUGH_MEMORY after the texture
 * overflow callback runs. otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmCreateTextureSurface(PKMSURFACEDESC pSurfaceDesc, KMINT32 nWidth,
                                KMINT32 nHeight, KMTEXTURETYPE nTextureType);
/* copy the texture at pTexture into the surface. while frame_dma_wait is 0, the
 * copy's DMA transfer can outlast the call. pTexture must then stay unchanged
 * until kmQueryFinishLastTextureDMA returns KMSTATUS_SUCCESS. with fAutoMipMap
 * or fDither TRUE, kmLoadTexture copies nothing and returns
 * KMSTATUS_INVALID_TEXTURE_TYPE. otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmLoadTexture(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                       KMBOOLEAN fAutoMipMap, KMBOOLEAN fDither);
/* set vertex_base to dwBaseAddress and vertex_size to dwVertexBufferSize.
 * kmCreateVertexBuffer lays the lists out from vertex_base. kmInitDevice sets
 * both fields from the profile, and kmSetSystemConfiguration sets vertex_base
 * to pVertexBuffer. kmfSetVertexBufferBaseAddress returns KMSTATUS_SUCCESS */
KMSTATUS kmfSetVertexBufferBaseAddress(KMDWORD dwBaseAddress,
                                       KMDWORD dwVertexBufferSize);
typedef struct _tagKMISYSTEMMETRICS {
    struct _tagNativeParams {
        KMDWORD NativeITPBase;
        KMDWORD NativeOBJBase;
        KMDWORD NativeRegBase;
        KMDWORD NativeITPLimit;
        KMDWORD NativeOBJLimit;
        KMDWORD NativeLastITPCurrent;
    } NativeParams[2];
    struct _tagFBParams {
        KMDWORD FBStartAddr[2];
        KMDWORD FBLineStride[2];
        KMDWORD XClip;
        KMDWORD YClip;
    } FBParams;
    KMDWORD RenderTimeOutCount;
    KMDWORD VertexTimeOutCount;
    KMDWORD OBJOverflowCount;
    KMDWORD ITPOverflowCount;
    KMDWORD DMADataAddress[2][KMI_LISTS];
    KMDWORD InternalVertexBufSize[KMI_LISTS];
    KMDWORD MaxVertexBufSize[KMI_LISTS];
    KMDWORD LastTATime;
    KMDWORD LastRenderTime;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
    KMDWORD Reserved4;
    KMDWORD Reserved5;
    KMDWORD Reserved6;
    KMDWORD Reserved7;
} KMISYSTEMMETRICS, *PKMISYSTEMMETRICS;
/* fill *pSystemMetrics in, but for its Reserved words, and return
 * KMSTATUS_SUCCESS. NativeParams[0] describes bank 1 of the tile accelerator,
 * and NativeParams[1] bank 0. FBLineStride holds field_offset[1], then
 * field_offset[0]. under KM_LATENCYMODEL_3V, FBStartAddr[0] is the write slot's
 * frame buffer start, and FBStartAddr[1] the other's. under KM_LATENCYMODEL_2V,
 * the two are swapped. DMADataAddress[s][list] is list's start in frame slot
 * s. it covers slots 0 and 1 whatever the write slot is, and never slots 2
 * and 3 */
KMSTATUS kmfGetInternalSystemMetrics(PKMISYSTEMMETRICS pSystemMetrics);
/* set vertex_timeout and render_timeout, and return KMSTATUS_SUCCESS. the
 * interrupt handler stops a transfer to the tile accelerator once more than
 * vertex_timeout checks find it unfinished. it stops a render once more than
 * render_timeout checks do. a render_timeout of 0 stops an unfinished render
 * at the first check. Kamui's own waits count vertical blanks against the
 * same limits. Kamui resets the renderer before each render while
 * render_timeout is 0. it also does on a BUS_REVISION of 4, 5, 6 or 8 */
KMSTATUS kmfSetTimeOutCount(KMDWORD nVertexTimeOut, KMDWORD nRenderTimeOut);
/* kmfInitializeYUVConverter's modes: the converter fills one texture, or a run
 * of them */
#define KMF_YUVCONVERT_ONE_TEXTURE 0
#define KMF_YUVCONVERT_NUMOF_TEXTURE 1
/* set the YUV converter to fill pSurface from macroblocks, xMBSize across and
 * yMBSize down, 1 to 64 each. the macroblocks hold 4:2:2 data for a TextureType
 * of KM_TEXTURE_YUV422, and 4:2:0 data for any other. it returns
 * KMSTATUS_SUCCESS */
KMSTATUS kmfInitializeYUVConverter(PKMSURFACEDESC pSurface, KMDWORD TextureType,
                                   KMDWORD ConvertMode, KMDWORD xMBSize,
                                   KMDWORD yMBSize);
/* send BufferSize bytes from pCommonBuffer to the tile accelerator ahead of
 * each modifier list. Kamui writes the list's type into bits 24 to 27 of the
 * buffer's first word. the buffer must stay writable until another call
 * replaces it or turns it off.
 *
 * with a BufferSize of 0, kmfSetCommonModifier turns the buffer off and returns
 * KMSTATUS_SUCCESS. otherwise pCommonBuffer and BufferSize must both be
 * multiples of 32. where one isn't, it turns the buffer off and returns
 * KMSTATUS_INVALID_ADDRESS. where both are, it returns KMSTATUS_SUCCESS */
KMSTATUS kmfSetCommonModifier(PKMDWORD pCommonBuffer, KMDWORD BufferSize);

/* render the lists as they stand into pTextureSurface, then start the lists
 * over. the surface must hold 16-bit texels and not be twiddled. it returns
 * KMSTATUS_INVALID_TEXTURE_TYPE for any other surface.
 *
 * kmRenderTexture counts vertical blanks against vertex_timeout and
 * render_timeout as it waits. a wait that runs out ends the call. it returns
 * (KMSTATUS)-1 when the renderer stays busy before the render is set up. under
 * KM_LATENCYMODEL_3V, it also returns (KMSTATUS)-1 when the tile accelerator
 * stays busy then. it returns (KMSTATUS)-2 when the renderer is busy again once
 * texture_render is set. under KM_LATENCYMODEL_2V, it returns (KMSTATUS)-3 when
 * render_busy stays set past render_timeout at the end. that holds whether or
 * not a render started. otherwise it returns KMSTATUS_SUCCESS */
/* @bug a tile accelerator still taking the lists past vertex_timeout starts no
 * render, but leaves render_busy set. no render runs to clear it. under
 * KM_LATENCYMODEL_3V kmRenderTexture still returns KMSTATUS_SUCCESS, and under
 * KM_LATENCYMODEL_2V (KMSTATUS)-3. while render_busy stays set, the
 * interrupt handler starts no render and moves no slot. it stays set until a
 * call clears it, as kmFlipFrameBuffer does once its first wait runs out */
KMSTATUS kmRenderTexture(PKMSURFACEDESC pTextureSurface);
/* read a surface back into pTexture */
KMSTATUS kmGetTexture(PKMDWORD pTexture, PKMSURFACEDESC pSurfaceDesc);
KMSTATUS kmFreeTexture(PKMSURFACEDESC pSurfaceDesc);
/* set the rectangle of pixels Kamui draws in, up to 2047 on each axis. a 24-bit
 * frame buffer clips on even pixels, with the low edges rounded up and the high
 * edges down. it returns KMSTATUS_INVALID_PARAMETER for a minimum above its
 * maximum, and otherwise KMSTATUS_SUCCESS */
KMSTATUS kmSetPixelClipping(KMINT32 Xmin, KMINT32 Ymin, KMINT32 Xmax,
                            KMINT32 Ymax);
/* set the width of every stride texture to nWidth texels, a multiple of 32 */
KMSTATUS kmSetStrideWidth(KMINT32 nWidth);
/* frame buffer pixel formats */
typedef enum {
    KM_DSPBPP_RGB565 = 0,
    KM_DSPBPP_RGB555 = 1,
    KM_DSPBPP_ARGB1555 = 3,
    KM_DSPBPP_RGB888 = 4,
    KM_DSPBPP_ARGB8888 = 5
} KMBPPMODE;
/* convert a frame buffer that kmGetTexture read back into a BMP's pixel rows.
 * the nWidth by nHeight 16-bit pixels of pInputData go to pOutputData. the
 * bottom row comes first, at 3 bytes a pixel, blue first. a BMP pads each row
 * to a multiple of 4 bytes, and this doesn't. each channel's bits go to the top
 * of its byte, and the bits below them are 0. it returns KMSTATUS_SUCCESS */
/* @bug no case converts an nBpp of KM_DSPBPP_RGB888 or KM_DSPBPP_ARGB8888. each
 * pixel then goes out as three bytes nothing has set. the port returns
 * KMSTATUS_INVALID_DISPLAY_MODE for either */
KMSTATUS kmuConvertFBtoBMP(PKMDWORD pOutputData, PKMDWORD pInputData,
                           KMINT32 nWidth, KMINT32 nHeight, KMBPPMODE nBpp);
/* texture types: the pixel format in the low byte, and the kind in the high
 * byte, where a kind ending in _MM has mipmaps */
#define KM_TEXTURE_ARGB1555 0x00
#define KM_TEXTURE_RGB565 0x01
#define KM_TEXTURE_ARGB4444 0x02
#define KM_TEXTURE_YUV422 0x03
#define KM_TEXTURE_BUMP 0x04
#define KM_TEXTURE_TWIDDLED 0x0100
#define KM_TEXTURE_TWIDDLED_MM 0x0200
#define KM_TEXTURE_VQ 0x0300
#define KM_TEXTURE_VQ_MM 0x0400
#define KM_TEXTURE_PALETTIZE4 0x0500
#define KM_TEXTURE_PALETTIZE4_MM 0x0600
#define KM_TEXTURE_PALETTIZE8 0x0700
#define KM_TEXTURE_PALETTIZE8_MM 0x0800
#define KM_TEXTURE_RECTANGLE 0x0900
#define KM_TEXTURE_STRIDE 0x0b00
#define KM_TEXTURE_TWIDDLED_RECTANGLE 0x0d00
#define KM_TEXTURE_BMP 0x0e00 /* kmuCreateTwiddledTexture's input */
#define KM_TEXTURE_BMP_MM 0x0f00
#define KM_TEXTURE_SMALLVQ 0x1000
#define KM_TEXTURE_SMALLVQ_MM 0x1100
/* texture side lengths, in texels */
#define KM_MAPSIZE_1 1
#define KM_MAPSIZE_2 2
#define KM_MAPSIZE_4 4
#define KM_MAPSIZE_8 8
#define KM_MAPSIZE_16 16
#define KM_MAPSIZE_32 32
#define KM_MAPSIZE_64 64
#define KM_MAPSIZE_128 128
#define KM_MAPSIZE_256 256
#define KM_MAPSIZE_512 512
#define KM_MAPSIZE_1024 1024
/* twiddle a square image of 32-bit texels, a KM_TEXTURE_BMP, into a 16-bit
 * texture. USize, its side, must be a power of two from 8 through 1024. bDither
 * and bAutoMipMap each overwrite the input. nTextureType's low byte gives the
 * output's format: KM_TEXTURE_ARGB1555, KM_TEXTURE_RGB565 or
 * KM_TEXTURE_ARGB4444. it returns KMSTATUS_INVALID_TEXTURE_TYPE for a USize out
 * of range or any other format */
KMSTATUS kmuCreateTwiddledTexture(PKMDWORD pOutputTexture,
                                  PKMDWORD pInputTexture, KMBOOLEAN bAutoMipMap,
                                  KMBOOLEAN bDither, KMINT32 USize,
                                  KMTEXTURETYPE nTextureType);
/* pixel format values of a texture word */
#define KM_PIXELFORMAT_ARGB1555 0x00000000
#define KM_PIXELFORMAT_RGB565 0x08000000
#define KM_PIXELFORMAT_ARGB4444 0x10000000
#define KM_PIXELFORMAT_YUV422 0x18000000
#define KM_PIXELFORMAT_BUMP 0x20000000
#define KM_PIXELFORMAT_PALETTIZED_4BPP 0x28000000
#define KM_PIXELFORMAT_PALETTIZED_8BPP 0x30000000

/* the bits of a polygon header's four words, as the tile accelerator reads
 * them. PCW_ marks the parameter control word's bits, ISP_ the ISP word's,
 * TSP_ the TSP word's and TEX_ the texture word's.
 *
 * the control word's top three bits, PCW_TYPE, give the parameter's type: a
 * polygon or modifier volume header, a sprite header or a user clip */
#define PCW_POLYGON 0x80000000
#define PCW_SPRITE 0xa0000000
#define PCW_USER_CLIP 0x20000000
#define PCW_TYPE 0xe0000000
#define PCW_SPRITE_BIT 0x20000000
#define PCW_LIST 0x07000000 /* a ListType */
#define PCW_MODIFIER_LIST 0x01000000
#define PCW_GROUP 0x00800000
#define PCW_STRIP 0x000c0000
#define PCW_CLIP 0x00030000
#define PCW_SHADOW 0x00000080
#define PCW_VOLUMES 0x00000040 /* a second TSP and texture word */
#define PCW_COLOR 0x00000030
#define PCW_COLOR_HIGH 0x00000020
#define PCW_COLOR_LOW 0x00000010
#define PCW_TEXTURE 0x00000008
#define PCW_OFFSET 0x00000004 /* each vertex holds an offset color */
#define PCW_GOURAUD 0x00000002
#define PCW_UV16 0x00000001
/* a field's _SHIFT is its low bit, where a mode is shifted into it */
#define PCW_LIST_SHIFT 24
#define PCW_STRIP_SHIFT 18
#define PCW_CLIP_SHIFT 16
#define PCW_SHADOW_SHIFT 7
#define PCW_VOLUMES_SHIFT 6
#define PCW_COLOR_SHIFT 4
#define PCW_TEXTURE_SHIFT 3
#define PCW_GOURAUD_SHIFT 1

#define ISP_DEPTH 0xe0000000
#define ISP_CULL 0x18000000
#define ISP_Z_WRITE_DISABLE 0x04000000
#define ISP_TEXTURE 0x02000000 /* a texture: each vertex holds UVs */
#define ISP_OFFSET 0x01000000 /* each vertex holds an offset color */
#define ISP_GOURAUD 0x00800000
#define ISP_UV16 0x00400000 /* 16-bit UVs, both in one word */
#define ISP_EXACT_D 0x00100000
#define ISP_DEPTH_SHIFT 29
#define ISP_CULL_SHIFT 27
#define ISP_TEXTURE_SHIFT 25
#define ISP_OFFSET_SHIFT 24
#define ISP_GOURAUD_SHIFT 23
#define ISP_UV16_SHIFT 22

#define TSP_SRC 0xe0000000 /* the source blend factor */
#define TSP_DST 0x1c000000 /* the destination blend factor */
#define TSP_SRC_SELECT 0x02000000
#define TSP_DST_SELECT 0x01000000
#define TSP_FOG 0x00c00000
#define TSP_COLOR_CLAMP 0x00200000
#define TSP_ALPHA 0x00100000
#define TSP_IGNORE_ALPHA 0x00080000
#define TSP_FLIP 0x00060000
#define TSP_CLAMP 0x00018000
#define TSP_SUPERSAMPLE 0x00001000
#define TSP_MIPMAP_D 0x00000f00 /* a vertex context's MipMapAdjust */
#define TSP_SHADING 0x000000c0
/* the size codes of a texture's width, in TSP_U_SIZE, and of its height, in
 * TSP_V_SIZE. TSP_UV_SIZE holds both */
#define TSP_U_SIZE 0x00000038
#define TSP_V_SIZE 0x00000007
#define TSP_UV_SIZE 0x0000003f
#define TSP_SRC_SHIFT 29
#define TSP_DST_SHIFT 26
#define TSP_FOG_SHIFT 22
#define TSP_FLIP_SHIFT 17
#define TSP_CLAMP_SHIFT 15
#define TSP_MIPMAP_D_SHIFT 8
#define TSP_SHADING_SHIFT 6
#define TSP_U_SIZE_SHIFT 3

#define TEX_MIPMAP 0x80000000
#define TEX_VQ 0x40000000
#define TEX_FORMAT 0x38000000 /* a KM_PIXELFORMAT_ value */
#define TEX_NOT_TWIDDLED 0x04000000
#define TEX_STRIDE 0x02000000
/* a palettized texture's palette bank, in units of 16 colors. the field lies
 * over TEX_NOT_TWIDDLED and TEX_STRIDE, which only the other formats use */
#define TEX_PALETTE 0x07e00000
#define TEX_PALETTE_SHIFT 21
/* the texture's offset in video memory, divided by 8. TEX_ADDRESS_SHIFT is
 * the shift that divides it */
#define TEX_ADDRESS 0x001fffff
#define TEX_ADDRESS_SHIFT 3

/* the video chips kmuSetTarget chooses among, for the two pass table calls
 * below */
#define KMU_TARGET_ARC1 0x00000001
#define KMU_TARGET_CLX1 0x00000002
#define KMU_TARGET_CLX2 0x00000003
typedef KMUINT32 KMUPASSSTATUS;
#define KMU_PASS_OK 0
#define KMU_PASS_ERROR_VERTEXCONTEXT 1
#define KMU_PASS_ERROR_VERTEXCONTEXT_PASS 2
#define KMU_PASS_ERROR_PARAMTYPE 3
#define KMU_PASS_ERROR_LISTTYPE 4
#define KMU_PASS_ERROR_MIPMAP_D_ADJUST 5
#define KMU_PASS_ERROR_FOGMODE 6
#define KMU_PASS_ERROR_FILTERMODE 7
#define KMU_PASS_ERROR_TEXTURESHADINGMODE 8
#define KMU_PASS_ERROR_COLORTYPE 9
#define KMU_PASS_ERROR_SHADINGMODE 10
#define KMU_PASS_ERROR_USERCLIPMODE 11
#define KMU_PASS_ERROR_TRILINEAR_SETTING 12
#define KMU_PASS_ERROR_SPRITE_SETTING 13
#define KMU_PASS_ERROR_BLENDINGMODE_SETTING 14
#define KMU_PASS_ERROR_MODIFIER_SETTING 15
#define KMU_PASS_ERROR_NOT_IMPLEMENTED 120
KMSTATUS kmuSetTarget(KMDWORD dwTarget);
/* make the pass table that draws pVertexContext. on a CLX chip, the CLX1 or the
 * CLX2, it takes these steps:
 * - for a null pVertexContext, it returns KMU_PASS_ERROR_VERTEXCONTEXT;
 * - *pPass gets the number of passes: two for a trilinear filter's opaque
 *   first pass, three for a translucent one, and otherwise one;
 * - for a null ppVertexContextTable, it returns KMU_PASS_OK, with that count
 *   alone;
 * - for an nNumContext below the count, it returns
 *   KMU_PASS_ERROR_VERTEXCONTEXT_PASS, with nothing copied;
 * - each of the table's first *pPass contexts gets a copy of pVertexContext;
 * - a trilinear filter's passes after the first get their own ListType,
 *   FilterMode, blending modes, bSRCSel and bDSTSel.
 * the table must hold three pointers, however few the passes.
 *
 * on the ARC1 it writes nothing and returns KMU_PASS_ERROR_NOT_IMPLEMENTED. on
 * any other target it writes nothing. it returns KMU_PASS_OK otherwise */
KMUPASSSTATUS kmuGeneratePassTable(PKMVERTEXCONTEXT pVertexContext,
                                   KMUINT32 nNumContext,
                                   PPKMVERTEXCONTEXT ppVertexContextTable,
                                   PKMUINT32 pPass);
/* check each of the table's nNumContext passes against the target chip's rules.
 * it returns the first failure's error, and sets *pPass to the pass at fault,
 * counted from 1. a null entry fails as KMU_PASS_ERROR_VERTEXCONTEXT. an
 * nNumContext of 0 fails as KMU_PASS_ERROR_VERTEXCONTEXT_PASS, with *pPass 0.
 * for a table that passes, it returns KMU_PASS_OK and leaves *pPass as it was.
 *
 * on a CLX chip, the trilinear rule reads the two entries after each pass. the
 * table must therefore end in two null pointers, past its nNumContext passes */
/* @bug for a null entry, *pPass gets the entry's index, counted from 0 */
KMUPASSSTATUS kmuCheckPassTable(PPKMVERTEXCONTEXT ppVertexContextTable,
                                KMUINT32 nNumContext, PKMUINT32 pPass);
/* store the free bytes of texture memory in *pSizeOfTexture, counting idle
 * blocks and free VQ page slots. store the bytes of its largest free or idle
 * block in *pMaxBlockSizeOfTexture. it returns KMSTATUS_SUCCESS */
KMSTATUS kmGetFreeTextureMem(PKMUINT32 pSizeOfTexture,
                             PKMUINT32 pMaxBlockSizeOfTexture);
/* sort every video memory list, then move the textures down over the free space
 * between them. it returns kmiFBGarbageCollect's status */
KMSTATUS kmGarbageCollectTexture(void);
/* KMSTATUS_SUCCESS when kmiCopyToFrameBuffer's last transfer by DMA has
 * finished, or when frame_dma_wait makes it wait for each transfer. otherwise
 * KMSTATUS_NOT_FINISH_DMA */
KMSTATUS kmQueryFinishLastTextureDMA(void);
KMSTATUS kmSetFogTableColor(KMPACKEDARGB FogTableColor);
/* pfFogTable holds 128 densities from 0 to 1, by depth */
KMSTATUS kmSetFogTable(PKMFLOAT pfFogTable);
KMSTATUS kmSetFogDensity(KMDWORD fogDensity);

#define KM_TEXTURE_YUV420 0x06 /* a kmLoadYUVTexture input format */
/* load macroblocks of 16 by 16 texels from pTexture into pSurfaceDesc, through
 * the YUV converter. pTexture must be 32-byte aligned. nFormat is
 * KM_TEXTURE_YUV420, 384 bytes a macroblock, or KM_TEXTURE_YUV422, 512 bytes.
 * nWidth and nHeight count macroblocks across and down, 1 to 64 each. a count
 * of 1 by 1 loads the surface as one texture, USize / 16 by VSize / 16
 * macroblocks. both its sides must then be at least 16. any larger count loads
 * nWidth by nHeight macroblocks as a run of textures, as
 * KMF_YUVCONVERT_NUMOF_TEXTURE does. the surface must not be mipmapped,
 * twiddled, VQ or palettized. its PixelFormat must share a bit with
 * KM_PIXELFORMAT_YUV422, which an ARGB1555 or bump surface's doesn't.
 * bWaitEndOfDMA TRUE waits for the transfer to finish.
 *
 * it returns KMSTATUS_INVALID_ADDRESS for an unaligned pTexture, and
 * KMSTATUS_INVALID_TEXTURE_TYPE for another surface, format or count. it
 * returns KMSTATUS_HARDWARE_NOT_PRESENTED when the transfer is not queued, and
 * else KMSTATUS_SUCCESS */
KMSTATUS kmLoadYUVTexture(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                          KMINT32 nWidth, KMINT32 nHeight, KMINT32 nFormat,
                          KMBOOLEAN bWaitEndOfDMA);
/* create two surfaces of one size and type, each allocated separately, and
 * free the first when the second fails */
KMSTATUS kmCreateCombinedTextureSurface(PKMSURFACEDESC pSurfaceDesc1,
                                        PKMSURFACEDESC pSurfaceDesc2,
                                        KMINT32 nWidth, KMINT32 nHeight,
                                        KMTEXTURETYPE nTextureType);
/* create nTexture surfaces side by side in one run of texture memory, from
 * pSurfaceDesc[0]. it returns KMSTATUS_INVALID_TEXTURE_TYPE for a small VQ
 * type. when a surface finds no memory, the surfaces before it keep theirs */
KMSTATUS kmCreateContiguousTextureSurface(PKMSURFACEDESC pSurfaceDesc,
                                          KMINT32 nTexture, KMINT32 nWidth,
                                          KMINT32 nHeight,
                                          KMTEXTURETYPE nTextureType);
/* load part of a texture into its surface. kmLoadTextureBlock loads block
 * nBlockNum, where a block is nBlockSize * 32 bytes. kmLoadTexturePart loads
 * nSize bytes at nOffset, each first rounded down to a multiple of 4. a part
 * that runs past the texture's end stops there. in a 16-bit twiddled texture
 * with mipmaps, blocks and offsets count from the fifth byte. neither call can
 * load such a texture's first four.
 *
 * both return KMSTATUS_INVALID_TEXTURE_TYPE for a small VQ texture. a part that
 * starts at or past the texture's end loads nothing. kmLoadTextureBlock then
 * returns KMSTATUS_INVALID_BLOCKNUMBER, and kmLoadTexturePart
 * KMSTATUS_INVALID_ADDRESS. kmLoadTexturePart returns KMSTATUS_SUCCESS for an
 * nSize below 4, before any other test. otherwise both return
 * KMSTATUS_SUCCESS */
KMSTATUS kmLoadTextureBlock(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                            KMUINT32 nBlockNum, KMUINT32 nBlockSize);
KMSTATUS kmLoadTexturePart(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                           KMUINT32 nOffset, KMUINT32 nSize);
/* load a rectangle of 16-bit texels, width by height, into a rectangle or
 * stride texture at dst_X, dst_Y. the rectangle comes from src_X, src_Y of a
 * source whose rows are src_U texels wide. with src_U 0, it comes from the
 * source's start, in rows width texels wide. it returns
 * KMSTATUS_INVALID_TEXTURE_TYPE for a twiddled, mipmapped, VQ or palettized
 * surface, and KMSTATUS_SUCCESS for any other */
KMSTATUS kmLoadRectangleTexturePart(PKMSURFACEDESC pSurfaceDesc,
                                    PKMDWORD pTexture, KMUINT32 width,
                                    KMUINT32 height, KMUINT32 dst_X,
                                    KMUINT32 dst_Y, KMUINT32 src_X,
                                    KMUINT32 src_Y, KMUINT32 src_U);
/* load a VQ texture's codebook into its surface. the texture type determines
 * the codebook size */
KMSTATUS kmLoadVQCodebook(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture);
/* reload one level of a mipmapped texture into its surface: the level
 * nMipmapCount texels on a side, from pTexture */
KMSTATUS kmReLoadMipmap(PKMSURFACEDESC pSurfaceDesc, PKMVOID pTexture,
                        KMINT32 nMipmapCount);

/* vertex types 0 to 2, in the layout the video chip reads */
typedef struct tagKMVERTEX0 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMPACKEDARGB uBaseRGB;
    KMDWORD Reserved2;
} KMVERTEX0, *PKMVERTEX0;
typedef struct tagKMVERTEX1 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fBaseAlpha;
    KMFLOAT fBaseRed;
    KMFLOAT fBaseGreen;
    KMFLOAT fBaseBlue;
} KMVERTEX1, *PKMVERTEX1;
typedef struct tagKMVERTEX2 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMFLOAT fBaseIntensity;
    KMDWORD Reserved2;
} KMVERTEX2, *PKMVERTEX2;

typedef enum { KM_VERTEXTYPE_00 = 0, KM_VERTEXTYPE_03 = 3 } KMVERTEXTYPE;
/* vertex type 3. its control word marks whether the strip continues after
 * it */
typedef struct tagKMVERTEX3 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fU;
    KMFLOAT fV;
    KMPACKEDARGB uBaseRGB;
    KMPACKEDARGB uOffsetRGB;
} KMVERTEX3, *PKMVERTEX3;
#define KM_VERTEXPARAM_NORMAL 0xe0000000
#define KM_VERTEXPARAM_ENDOFSTRIP 0xf0000000

/* vertex types 4 and up, in the layout the video chip reads. from type 9 on,
 * the 1m values are for the second volume of a polygon a modifier volume
 * touches */
typedef struct tagKMVERTEX4 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD dwUV;
    KMDWORD Reserved0;
    KMPACKEDARGB uBaseRGB;
    KMPACKEDARGB uOffsetRGB;
} KMVERTEX4, *PKMVERTEX4;
typedef struct tagKMVERTEX5 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fU;
    KMFLOAT fV;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMFLOAT fBaseAlpha;
    KMFLOAT fBaseRed;
    KMFLOAT fBaseGreen;
    KMFLOAT fBaseBlue;
    KMFLOAT fOffsetAlpha;
    KMFLOAT fOffsetRed;
    KMFLOAT fOffsetGreen;
    KMFLOAT fOffsetBlue;
} KMVERTEX5, *PKMVERTEX5;
typedef struct tagKMVERTEX6 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD dwUV;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMDWORD Reserved2;
    KMFLOAT fBaseAlpha;
    KMFLOAT fBaseRed;
    KMFLOAT fBaseGreen;
    KMFLOAT fBaseBlue;
    KMFLOAT fOffsetAlpha;
    KMFLOAT fOffsetRed;
    KMFLOAT fOffsetGreen;
    KMFLOAT fOffsetBlue;
} KMVERTEX6, *PKMVERTEX6;
typedef struct tagKMVERTEX7 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fU;
    KMFLOAT fV;
    KMFLOAT fBaseIntensity;
    KMFLOAT fOffsetIntensity;
} KMVERTEX7, *PKMVERTEX7;
typedef struct tagKMVERTEX8 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD dwUV;
    KMDWORD Reserved0;
    KMFLOAT fBaseIntensity;
    KMFLOAT fOffsetIntensity;
} KMVERTEX8, *PKMVERTEX8;
typedef struct tagKMVERTEX9 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMPACKEDARGB uBaseRGB0m;
    KMPACKEDARGB uBaseRGB1m;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
} KMVERTEX9, *PKMVERTEX9;
typedef struct tagKMVERTEX10 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fBaseIntensity0m;
    KMFLOAT fBaseIntensity1m;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
} KMVERTEX10, *PKMVERTEX10;
typedef struct tagKMVERTEX11 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fU0m;
    KMFLOAT fV0m;
    KMPACKEDARGB uBaseRGB0m;
    KMPACKEDARGB uOffsetRGB0m;
    KMFLOAT fU1m;
    KMFLOAT fV1m;
    KMPACKEDARGB uBaseRGB1m;
    KMPACKEDARGB uOffsetRGB1m;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
} KMVERTEX11, *PKMVERTEX11;
typedef struct tagKMVERTEX12 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD dwUV0m;
    KMDWORD Reserved0;
    KMPACKEDARGB uBaseRGB0m;
    KMPACKEDARGB uOffsetRGB0m;
    KMDWORD dwUV1m;
    KMDWORD Reserved1;
    KMPACKEDARGB uBaseRGB1m;
    KMPACKEDARGB uOffsetRGB1m;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
    KMDWORD Reserved4;
    KMDWORD Reserved5;
} KMVERTEX12, *PKMVERTEX12;
typedef struct tagKMVERTEX13 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMFLOAT fU0m;
    KMFLOAT fV0m;
    KMFLOAT fBaseIntensity0m;
    KMFLOAT fOffsetIntensity0m;
    KMFLOAT fU1m;
    KMFLOAT fV1m;
    KMFLOAT fBaseIntensity1m;
    KMFLOAT fOffsetIntensity1m;
    KMDWORD Reserved0;
    KMDWORD Reserved1;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
} KMVERTEX13, *PKMVERTEX13;
typedef struct tagKMVERTEX14 {
    KMDWORD ParamControlWord;
    KMFLOAT fX;
    KMFLOAT fY;
    union {
        KMFLOAT fZ;
        KMFLOAT fInvW;
    } u;
    KMDWORD dwUV0m;
    KMDWORD Reserved0;
    KMFLOAT fBaseIntensity0m;
    KMFLOAT fOffsetIntensity0m;
    KMDWORD dwUV1m;
    KMDWORD Reserved1;
    KMFLOAT fBaseIntensity1m;
    KMFLOAT fOffsetIntensity1m;
    KMDWORD Reserved2;
    KMDWORD Reserved3;
    KMDWORD Reserved4;
    KMDWORD Reserved5;
} KMVERTEX14, *PKMVERTEX14;
/* a sprite, vertex type 16 */
typedef struct tagKMVERTEX16 {
    KMDWORD ParamControlWord;
    KMFLOAT fAX;
    KMFLOAT fAY;
    union {
        KMFLOAT fAZ;
        KMFLOAT fAInvW;
    } uA;
    KMFLOAT fBX;
    KMFLOAT fBY;
    union {
        KMFLOAT fBZ;
        KMFLOAT fBInvW;
    } uB;
    KMFLOAT fCX;
    KMFLOAT fCY;
    union {
        KMFLOAT fCZ;
        KMFLOAT fCInvW;
    } uC;
    KMFLOAT fDX;
    KMFLOAT fDY;
    KMDWORD Reserved0;
    KMDWORD dwUVA;
    KMDWORD dwUVB;
    KMDWORD dwUVC;
} KMVERTEX16, *PKMVERTEX16;

/* start a strip, sending its global parameter */
KMSTATUS kmStartVertexStrip(PKMVERTEXBUFFDESC pBufferDesc);
/* send the StructSize bytes of the vertex at pVertex to the current list, and
 * record VertexType in kmiCurrentListState.Reserved0. StructSize must be 32 or
 * 64. it returns KMSTATUS_SUCCESS */
KMSTATUS kmSetVertex(PKMVERTEXBUFFDESC pBufferDesc, void *pVertex,
                     KMVERTEXTYPE VertexType, KMINT32 StructSize);
/* a list's write offset, in words from the list's start */
KMDWORD kmGetCurrentVertexOffset(KMINT32 ListType);
/* move a list's write pointer to VertexOffset words from its start */
KMSTATUS kmChangeVertexOffset(KMINT32 ListType, KMDWORD VertexOffset);
/* point kmiDstVertexBuffer at a list's write pointer, write VertexPCW there,
 * then advance the pointer IncPtr words */
KMSTATUS kmChangeVertexPCW(KMINT32 ListType, KMDWORD VertexPCW, KMDWORD IncPtr);
/* send a list to the tile accelerator by DMA, waiting while the DMA queue is
 * full. then move the list's write pointer back to its start, past its header.
 * the write pointer must be past the list's start */
KMSTATUS kmFlushVertexBuffer(KMINT32 ListType);
/* KMSTATUS_LAST_LIST_UNDER_DMA while the last kmFlushVertexBuffer's transfer
 * is waiting or running, else KMSTATUS_SUCCESS */
KMSTATUS kmQueryFinishFlushVertexBuffer(void);
/* copy Size bytes from SrcAdr to dstPtr. when both addresses and Size are
 * multiples of 8, the copy goes in pairs of longs. otherwise it goes as Size /
 * 4 longs. both addresses must be 4-byte aligned, and Size at least 4. FPSCR's
 * PR and SZ bits must be clear on entry, and are clear on return.
 *
 * no caller may use the result, whatever its type says. R0 is left holding
 * dstPtr | SrcAdr | Size after a copy by pairs. after a copy by longs, it holds
 * the last long copied */
PKMDWORD kmiMemCopy8(PKMDWORD dstPtr, PKMDWORD SrcAdr, KMDWORD Size);

/* start each list over past its header, in the vertex buffer bank kmRender last
 * flipped to. what was written to the lists is dropped, not rendered. under
 * KM_LATENCYMODEL_2V, kmResetPointer first resets the tile accelerator and sets
 * it up for the write slot's bank */
void kmResetPointer(void);

/* the video outputs. a display mode holds one in its low two bits. the
 * KM_DSPMODE_ bits above them give its scan, width and height. KM_DSPMODE_VGA
 * is VGA's only display mode */
typedef enum { KM_NTSC = 0, KM_VGA = 1, KM_PAL = 2 } KMVIDEOMODE;
#define KM_DSPMODE_INTERLACE 0x04
#define KM_DSPMODE_PSEUDONONINTERLACE 0x08
#define KM_DSPMODE_WIDTH_640 0x010
#define KM_DSPMODE_HEIGHT_480 0x020
/* with KM_PAL, a display mode's bit for an extended-height PAL mode. only
 * KAMUI_111 reads it. the PAL_EXT_CALLBACK callback picks the mode's height,
 * one of five */
#define KM_DSPMODE_HEIGHT_EXT 0x040
typedef enum { KM_DSPMODE_VGA = KM_VGA } KMDISPLAYMODE;

#define KM_PALETTE_ENTRY 1024
typedef union _tagKMPALETTEDATA {
    KMDWORD dwPaletteData[KM_PALETTE_ENTRY];
} KMPALETTEDATA, *PKMPALETTEDATA;

/* kmSetUserClipLevelAdjust's types. the display starts reading each field
 * some lines below the frame buffer's top. KM_LEVEL_ADJUST_NORMAL skips no
 * lines. KM_LEVEL_ADJUST_HALF skips 16 on VGA or in a 480-line mode, and 8
 * otherwise */
typedef enum _tagKMADJUSTTYPE {
    KM_LEVEL_ADJUST_NORMAL,
    KM_LEVEL_ADJUST_HALF
} KMADJUSTTYPE;

/* set the size below which polygons are culled to fCullVal, less its sign. it
 * returns KMSTATUS_SUCCESS */
KMSTATUS kmSetCullingRegister(KMFLOAT fCullVal);

/* the latency models. under the 3V model each list has two banks of vertex
 * buffer, under the 2V model one */
typedef enum { KM_LATENCYMODEL_3V = 0, KM_LATENCYMODEL_2V = 1 } KMLATENCYMODEL;
/* vertex buffer models. under KM_LATENCYMODEL_2V, a NOBUF model sends one list
 * straight to the tile accelerator, with no buffer. the model's low four bits
 * are that list's ListType */
typedef enum {
    KM_VERTEXBUFMODEL_NORMAL = 0x00,
    KM_VERTEXBUFMODEL_NOBUF_OPAQUE = 0x20,
    KM_VERTEXBUFMODEL_NOBUF_OPAQUE_MODIFIER = 0x21,
    KM_VERTEXBUFMODEL_NOBUF_TRANS = 0x22,
    KM_VERTEXBUFMODEL_NOBUF_TRANS_MODIFIER = 0x23,
    KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH = 0x24
} KMVERTEXBUFMODEL;

/* kmSetSystemConfiguration's flags */
#define KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER 0x00000001
#define KM_CONFIGFLAG_ENABLE_STRIPBUFFER 0x00000002
#define KM_CONFIGFLAG_ENABLE_2V_LATENCY 0x00000010
#define KM_CONFIGFLAG_NOWAITVSYNC 0x00000020
#define KM_CONFIGFLAG_USEDIRECTMODE 0x00010000
#define KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA 0x00100000

/* what kmSetSystemConfiguration sets up: the frame buffers, the texture
 * memory, and the vertex buffer with each list's percentage of it, by list
 * type */
typedef struct _tagKMSYSTEMCONFIGSTRUCT {
    KMDWORD dwSize;
    KMDWORD flags; /* KM_CONFIGFLAG_ bits */
    PKMSURFACEDESC *ppSurfaceDescArray; /* the front, then the back buffer */
    KMUINT32 nNumOfFrameBuffer;
    KMUINT32 nWidth;
    KMUINT32 nHeight;
    KMBPPMODE nBpp;
    KMUINT32 nTextureMemorySize;
    PKMVERTEXBUFFDESC pBufferDesc;
    PKMDWORD pVertexBuffer;
    KMUINT32 nVertexBufferSize;
    KMFLOAT fBufferSize[KMI_LISTS];
    KMDWORD reserved01;
    KMDWORD reserved02;
    KMDWORD reserved03;
    KMDWORD reserved04;
    KMDWORD reserved05;
    KMDWORD reserved06;
    KMDWORD reserved07;
    KMVERTEXBUFMODEL nVbufModel;
} KMSYSTEMCONFIGSTRUCT, *PKMSYSTEMCONFIGSTRUCT;

/* make everything pSystemConfigStruct describes: the frame buffers, the vertex
 * buffer and the tile accelerator's two buffers. kmSetSystemConfiguration first
 * empties video memory with kmiFBinit, and calls kmiDiscardRenderPipeline.
 *
 * the vertex buffer starts at pVertexBuffer, rounded up to 32 bytes. the bytes
 * that rounding skips come off nVertexBufferSize. a bank is what is left, and
 * under KM_LATENCYMODEL_3V half of that. each fBufferSize entry is a list's
 * percentage of a bank, by ListType. entries that sum to more than 100 are
 * scaled down in proportion to sum to 100.
 *
 * a list's size is its share of the bank, rounded down to a multiple of 8. the
 * layout reads each size as a count of words, and so do the numbers below. on a
 * chip with KMI_CAP_DUMMY_OPAQUE, an opaque size below 56 then grows by 56.
 * that is a list header's 8, kmiDummyOpaque's 32 and the 16 kept spare past
 * each list. when the sizes sum to more than the bank, the largest list gives
 * up the excess. when two lists tie for largest, the first gives it up. the
 * size that list is left with is then rounded down to a multiple of 32. last,
 * each size that isn't 0 shrinks by the 16 spare.
 *
 * under KM_CONFIGFLAG_USEDIRECTMODE, there is no vertex buffer. the lists in
 * pBufferDesc's fActiveList go straight to the tile accelerator.
 *
 * it returns KMSTATUS_NOT_ENOUGH_MEMORY when the tile accelerator's buffers
 * can't hold its region array and object pointer blocks. when those buffers
 * can't be had, it returns the allocation's status. otherwise
 * kmSetSystemConfiguration makes the frame buffers with kmiAllocSysConfig, and
 * returns its status */
KMSTATUS kmSetSystemConfiguration(PKMSYSTEMCONFIGSTRUCT pSystemConfigStruct);

/* the four calls below configure Kamui in stages, where
 * kmSetSystemConfiguration does it in one call. kmCreateFrameBufferSurface,
 * kmActivateFrameBuffer, and kmCreateVertexBuffer or kmCreateTABuffer each
 * record a request in kmiSystemConfig. the call that records the last of the
 * three kinds makes the configuration. kmCreateFrameBufferSurface never does:
 * it only records. the surfaces and pBufferDesc must stay valid until the
 * configuration is made. after that, each call takes effect at once */

/* record the surface as the next of kmiSystemConfig's two frame buffer
 * requests. once the configuration is made, kmCreateFrameBufferSurface also
 * allocates the surface, and clears it when fBufferClear is TRUE. it then
 * returns the allocation's status, and before that KMSTATUS_SUCCESS */
KMSTATUS kmCreateFrameBufferSurface(PKMSURFACEDESC pSurfaceDesc, KMINT32 nWidth,
                                    KMINT32 nHeight, KMBOOLEAN fStripBuffer,
                                    KMBOOLEAN fBufferClear);
/* make pPrimarySurfaceDesc the front buffer and pBackBufferSurfaceDesc the back
 * buffer. for a null descriptor, it returns KMSTATUS_INVALID_SURFACE and
 * changes nothing. otherwise kmActivateFrameBuffer records both descriptors,
 * fStripBuffer and fWaitVSync before any other test.
 *
 * once the configuration is made, the two surfaces must match. it returns
 * KMSTATUS_INVALID_SURFACE_TYPE where their fSurfaceFlags differ, and
 * KMSTATUS_INVALID_SURFACE_SIZE where their sizes differ. either failure leaves
 * the frame buffer registers as they were. otherwise fb_start takes the front
 * buffer, then the back. both fields' reads start in the front buffer. under
 * fStripBuffer TRUE, the second field's starts in the back buffer, and both
 * field offsets become 0.
 *
 * when it makes the configuration, it returns kmiAllocSysConfig's status.
 * otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmActivateFrameBuffer(PKMSURFACEDESC pPrimarySurfaceDesc,
                               PKMSURFACEDESC pBackBufferSurfaceDesc,
                               KMBOOLEAN fStripBuffer, KMBOOLEAN fWaitVSync);
/* give four lists vertex buffers: the opaque and translucent polygon lists and
 * their modifier lists. the buffers are laid out from
 * kmiDeviceExtension.vertex_base, in one bank under KM_LATENCYMODEL_2V and two
 * otherwise. kmCreateVertexBuffer also allocates the tile accelerator's two
 * buffers, and points pBufferDesc at the lists.
 *
 * each size counts words. on a chip with KMI_CAP_DUMMY_OPAQUE, the call first
 * adds kmiDummyOpaque's 32 words to the opaque size. a request recorded before
 * the configuration is made gets those words twice. it gets them once when the
 * call records it, and again when kmiAllocSysConfig makes it through this
 * call. each size that isn't 0 then shrinks by 16, kept spare past the list.
 *
 * it returns KMSTATUS_SUCCESS, or the allocation's status when the tile
 * accelerator's buffers can't be had. when it makes the configuration, it
 * returns kmiAllocSysConfig's status */
/* @bug the lists in use are chosen before the sizes shrink by 16. a buffered
 * list whose size is exactly 16 is then in use with no words.
 * kmiCopyDummyGlobalData writes its header through a null base. a nonzero size
 * below 16 wraps */
KMSTATUS kmCreateVertexBuffer(PKMVERTEXBUFFDESC pBufferDesc,
                              KMINT32 OpaquePolygonBuffer,
                              KMINT32 OpaqueModifierBuffer,
                              KMINT32 TransPolygonBuffer,
                              KMINT32 TransModifierBuffer);
/* allocate the tile accelerator's two buffers, TABuffer bytes between them. the
 * lists then go straight to the tile accelerator, with no vertex buffer. they
 * are the lists pBufferDesc->fActiveList marks, the punch-through list
 * excepted. it returns KMSTATUS_SUCCESS, or the allocation's status when that
 * fails. when it makes the configuration, it returns kmiAllocSysConfig's
 * status */
/* @bug where it records its request while others are still missing,
 * kmCreateTABuffer returns a status nothing has set. the port returns
 * KMSTATUS_SUCCESS there */
KMSTATUS kmCreateTABuffer(PKMVERTEXBUFFDESC pBufferDesc, KMINT32 TABuffer);
/* free the tile accelerator buffers kmCreateVertexBuffer or kmCreateTABuffer
 * last allocated, then forget the lists' headers. it returns kmiFBfreeEx's
 * status, and a failure leaves the headers as they were */
KMSTATUS kmDiscardVertexBuffer(PKMVERTEXBUFFDESC pBufferDesc);
/* wait for the tile accelerator to finish, running the wait-vsync callback, for
 * at most 10 vertical blanks. then set the latency and vertex buffer models,
 * and reset the slots. it returns KMSTATUS_SUCCESS */
KMSTATUS kmChangeLatencyModel(KMLATENCYMODEL LatencyModel,
                              KMVERTEXBUFMODEL VbufModel);

/* reset Kamui's driver state, then set the hardware up for video output
 * nVideoMode. nVideoMode passes through kmiGetProfileInt as the fallback of the
 * VideoMode key, which the fixed profile returns. for a mode outside KM_NTSC to
 * KM_PAL, kmInitDevice returns KMSTATUS_INVALID_VIDEO_MODE after the reset,
 * with the hardware not set up. otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmInitDevice(KMVIDEOMODE nVideoMode);
/* discard the render pipeline, then set the display up for nDisplayMode at
 * nBpp, and leave it blanked. fDither and fAntiAlias turn dithering and
 * anti-aliasing on. VGA shows 480 lines, and any other video output 240 a
 * field. KAMUI_111 adds PAL modes of other heights, which the PAL_EXT_CALLBACK
 * callback chooses among.
 *
 * nDisplayMode, fAntiAlias and fDither pass through kmiGetProfileInt, as the
 * fallbacks of its DisplayMode, AntiAlias and Dither keys. the fixed profile
 * returns them. before any test, video_mode becomes nDisplayMode's low two
 * bits, its video output. under KAMUI_111, an extended-height PAL mode then
 * runs the PAL_EXT_CALLBACK callback and sets pal_ext_mode.
 *
 * for an nBpp outside KMBPPMODE, it returns KMSTATUS_INVALID_DISPLAY_MODE and
 * sets nothing more up. a display mode whose low two bits are 3 names no video
 * output. it returns KMSTATUS_INVALID_DISPLAY_MODE too, but only after its
 * frame buffer and display registers are set up. no output's timing is set up.
 * otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmSetDisplayMode(KMDISPLAYMODE nDisplayMode, KMBPPMODE nBpp,
                          KMBOOLEAN fDither, KMBOOLEAN fAntiAlias);
/* blank the picture, discard the render pipeline, and reset the tile
 * accelerator and the renderer. it returns KMSTATUS_SUCCESS */
KMSTATUS kmStopDisplayFrameBuffer(void);
/* move the picture nXAdjust right and nYAdjust down from its origins. a move
 * across needs origin_x + nXAdjust above 10. a move down or up needs
 * origin_y1 + nYAdjust or origin_y2 + nYAdjust above 0. a refused move leaves
 * its axis as it was. moved down, the display reads fewer lines, so that the
 * picture still ends on screen. kmAdjustDisplayCenter returns
 * KMSTATUS_SUCCESS, even for a refused move. under KAMUI_111 it returns
 * KMSTATUS_OUT_OF_RANGE for a refused move */
/* @bug without KAMUI_111, only a move down rewrites the read size. a move to 0
 * or up keeps the lines an earlier move down took off */
KMSTATUS kmAdjustDisplayCenter(long nXAdjust, long nYAdjust);
/* make the interrupt handler move the slots on once in every nCount vertical
 * blanks it counts. the new count takes effect when the count under way runs
 * out. nCount must be at least 1. it returns KMSTATUS_SUCCESS */
KMSTATUS kmSetWaitVsyncCount(KMINT32 nCount);
/* take the background plane's colors and its ISP, TSP and texture words from
 * pVertexContext. it returns KMSTATUS_SUCCESS */
KMSTATUS kmSetBackGroundRenderState(PKMVERTEXCONTEXT pVertexContext);
/* write the background plane's packet from three vertices of VertexType.
 * VertexType must be 0 to 17, since it indexes kmiBackGroundPlaneFuncs
 * unchecked. for types 15 to 17, kmSetBackGroundPlane writes no packet and
 * returns KMSTATUS_INVALID_VERTEX_TYPE. otherwise it returns KMSTATUS_SUCCESS.
 * either way the packet's first word loses its low 20 bits. StructSize goes
 * unread */
KMSTATUS kmSetBackGroundPlane(PVOID pVertex[3], KMVERTEXTYPE VertexType,
                              KMINT32 StructSize);
KMSTATUS kmSetColorClampValue(KMPACKEDARGB MaxVal, KMPACKEDARGB MinVal);
/* send ListType a user clip of the tiles from Xmin, Ymin to Xmax, Ymax. a list
 * whose write offset isn't LIST_HEADER_WORDS, its opening header alone, first
 * gets a blank header. two copies of a sprite off the screen follow it. the
 * blank header keeps the global parameter's group bit and user clip mode. in a
 * modifier list it opens a modifier volume, and in any other list a sprite.
 * kmSetUserClipping returns KMSTATUS_SUCCESS */
KMSTATUS kmSetUserClipping(PKMVERTEXBUFFDESC pBufferDesc, KMINT32 ListType,
                           KMINT32 Xmin, KMINT32 Ymin, KMINT32 Xmax,
                           KMINT32 Ymax);

/* Kamui's internals */

/* the frame slots, each of which holds one frame's lists */
#define KMI_SLOTS 4
/* the bytes of an operand cache line */
#define CACHE_LINE 32
/* the levels a texture with mipmaps can have. level n is 1 << n texels on a
 * side, from 1 at level 0 to 1024 at level MIPMAP_LEVELS - 1 */
#define MIPMAP_LEVELS 11

/* the starts of a bank's four areas, as kmiInitializeDriver computes them from
 * the profile's sizes. kmiSetTAEnvironment is passed bank 0's and reads none of
 * them */
struct kmi_ta_layout {
    KMDWORD region_array;
    KMDWORD object_list;
    KMDWORD isp_params;
    KMDWORD tsp_params;
};

struct kmi_version_info {
    KMDWORD major, minor, revision, build;
    /* the driver's notice: 621 bytes, with no NUL after them, so not a C
     * string */
    char *copyright;
};

struct kmi_callback {
    PKMCALLBACKFUNC function;
    void *argument;
};

/* one of the tile accelerator's two banks: its start, and its register values
 * for the tile accelerator and the renderer */
struct kmi_ta_bank {
    /* where kmiSetTAEnvironment lays the bank out from. the bank takes
     * ta_buffer_size bytes. its ISP parameters come first, and its region array
     * and any dummy translucent object come last */
    KMDWORD start;
    KMDWORD region_base;
    KMDWORD unk_08;
    KMDWORD ol_base;
    KMDWORD ol_limit;
    KMDWORD next_opb_init;
    KMDWORD isp_base;
    KMDWORD isp_limit;
};

/* kmi_device_extension.slot_state's values. from SLOT_FILLING up, the states
 * are a frame's stages in order. an even state is a stage under way, and an odd
 * one a stage done. the negative states are no stage */
enum {
    /* ta_slot's state after an ISP parameter overflow. the interrupt handler
     * shows such a slot as it shows a rendered one */
    SLOT_OVERFLOW = -3,
    SLOT_FREE = -1, /* the slot holds no frame */
    SLOT_FILLING, /* the write slot, while Kamui writes its lists */
    SLOT_READY, /* the interrupt handler is to send its lists on */
    SLOT_IN_TA, /* the tile accelerator takes its lists */
    SLOT_TA_DONE, /* the frame waits for the renderer */
    SLOT_RENDERING, /* the renderer draws the frame */
    SLOT_RENDERED, /* the frame waits for the display */
    SLOT_SHOWN = 7 /* the display shows the frame */
};

/* kmi_device_extension.callback's indexes, one for each event, and CALLBACKS,
 * their count */
enum {
    END_RENDER_CALLBACK,
    VSYNC_CALLBACK,
    HSYNC_CALLBACK,
    TEXTURE_OVERFLOW_CALLBACK,
    STRIP_OVERRUN_CALLBACK,
    END_VERTEX_CALLBACK,
    END_YUV_CALLBACK,
    WAIT_VSYNC_CALLBACK,
    FATAL_ERROR_CALLBACK,
#ifdef KAMUI_111
    PAL_EXT_CALLBACK,
#endif
    CALLBACKS
};

/* capabilities' bits. with KMI_CAP_ISP_CURRENT, the chip's TA_ISP_CURRENT
 * register tells where a bank's ISP parameters end. kmiFinalizeRender copies
 * the background packet there. without the bit, it copies the packet to the
 * bank's isp_limit */
#define KMI_CAP_ISP_CURRENT 0x01
/* the chip reports the field and the scan line in SYNC_STATUS */
#define KMI_CAP_SYNC_STATUS 0x02
/* the frame buffer, texture and VQ page allocators choose a block's bank by
 * the room available in each bank rather than use a fixed bank */
#define KMI_CAP_BALANCE_BANKS 0x04
/* Kamui resets the renderer before each render */
#define KMI_CAP_RESET_BEFORE_RENDER 0x10
/* each tile takes two region array entries. the first draws its lists, and the
 * second writes the tile out. with dummy_translucent set, a tile takes four.
 * the second then draws the dummy translucent object, and the fourth writes the
 * tile out */
#define KMI_CAP_TWO_ENTRIES 0x20
/* kmRender writes kmiDummyOpaque into the opaque list, and the opaque list's
 * vertex buffer grows to hold it */
#define KMI_CAP_DUMMY_OPAQUE 0x40
/* each region array opens with a blank entry, which draws no list and writes
 * no tile out. kmiInitializeDevice sets the bit only for a BUS_REVISION its
 * switch doesn't list */
#define KMI_CAP_DUMMY_REGION 0x80

/* kmi_device_extension.fb_read_size's line field, bits 10 to 19: the lines
 * read, less one */
#define READ_LINES 0x3ff
#define READ_LINES_SHIFT 10
/* the bits that hold a video output: all of a KMVIDEOMODE's, and a display
 * mode's lowest two */
#define VIDEO_OUTPUT 3
/* kmi_device_extension.regions_stale's bits for both banks */
#define BOTH_BANKS 3

/* the video chip's and the driver's state. kmiDeviceExtension is the one
 * instance */
struct kmi_device_extension {
    struct kmi_version_info *version;
    KMDWORD core; /* the chip's core, 5 or 6. Kamui runs only on 6 */
    /* the chip's KMI_CAP_ bits, which kmiInitializeDevice sets by BUS_REVISION.
     * kmfSetTimeOutCount also sets and clears KMI_CAP_RESET_BEFORE_RENDER. bit
     * 3 has no name. it is set for a BUS_REVISION above 2, and nothing tests
     * it */
    KMDWORD capabilities;
    unsigned char unk_00c[8];
    KMDWORD memory_alignment;
    /* video memory's bytes: 8 MB, or 16 MB under the profile's
     * EnableTexture16MB key */
    KMDWORD texture_memory_size;
    KMDWORD unk_01c;
    KMINT32 video_mode;
    KMINT32 display_mode;
    KMINT32 bpp; /* the frame buffer's KMBPPMODE */
    KMBOOLEAN dither;
    KMBOOLEAN anti_alias;
#ifdef KAMUI_111
    /* the index into pal_heights of an extended-height PAL mode's height, as
     * the PAL_EXT_CALLBACK callback chose it */
    KMINT32 pal_ext_mode;
#endif
    /* whether the frame buffer is drawn a strip at a time */
    KMBOOLEAN strip_buffer;
    KMINT32 level_adjust; /* the kmSetUserClipLevelAdjust type */
    KMINT32 skip_lines; /* the lines level_adjust skips at the top */
    KMDWORD fb_width; /* the frame buffer's line length in longs, less one */
    KMDWORD fb_lines; /* the frame buffer's line count, less one */
    KMDWORD display_width;
    KMDWORD display_height;
    /* kmAdjustDisplayCenter's offsets. Kamui adds them to the picture's origins
     * to make video_start_x and video_start_y. each video output sets the
     * origins: origin_x across, and origin_y1 and origin_y2 down for the two
     * fields */
    KMINT32 offset_x;
    KMINT32 offset_y;
    KMINT32 origin_x;
    KMINT32 origin_y1;
    KMINT32 origin_y2;
    KMDWORD polling_ta;
    /* the options kmiSetTAEnvironment takes. kmiFBControl sets
     * OPTION_BY_COLUMNS for anti-aliasing, which renders the frame twice as
     * wide. while OPTION_BY_COLUMNS is set, the region arrays list the tiles
     * by columns */
    KMDWORD ta_options;
    struct kmi_ta_layout ta_layout[2];
    /* each bank's limit as kmiInitializeDriver sets it. nothing reads either */
    KMDWORD bank_limit[2];
    KMDWORD isp_size;
    KMDWORD tsp_size;
    KMINT32 palette_mode;
    KMINT32 alpha_threshold;
    /* the background plane. its packet starts with the ISP, TSP and texture
     * words */
    KMDWORD background_packet[62];
    KMDWORD background_size; /* the packet's size in bytes */
    KMDWORD background_isp;
    KMDWORD background_tsp;
    KMDWORD background_texture;
    KMDWORD background_skip; /* the plane tag's skip, shadow and bypass bits */
    KMDWORD background_depth;
    /* the plane's tag: background_skip's bits, and the word offset of the
     * plane's packet in the ISP parameters */
    KMDWORD background_tag;
    KMDWORD background_base_color;
    KMDWORD background_offset_color;
    /* a bit for each bank whose region array is to be rebuilt. bank b's bit is
     * b + 1 */
    KMINT32 regions_stale;
    /* set when translucent polygons are left in the order they were sent */
    KMBOOLEAN presort;
    KMBOOLEAN global_clip;
    KMDWORD global_clip_width;
    KMDWORD global_clip_height;
    /* another_modifier is set while kmUseAnotherModifier has both modifier
     * lists share one's object pointer blocks. another_modifier_list is the
     * ListType of the list they share */
    KMBOOLEAN another_modifier;
    KMINT32 another_modifier_list;
    /* the strip length of a context that does not set its own */
    KMDWORD strip_length;
    /* the countdown to the slots' next move. the interrupt handler takes one
     * off it at each vertical blank it counts. when the countdown falls below
     * 0, the handler lets the slots move and sets it to vsync_wait again */
    KMINT32 vsync_remaining;
    /* the kmSetWaitVsyncCount count, less one */
    KMINT32 vsync_wait;
    /* the fWaitVSync of the frame buffers kmActivateFrameBuffer last set */
    KMBOOLEAN wait_vsync;
    KMDWORD unk_1ec;
    unsigned char unk_1f0[0x18];
    /* render_busy is nonzero while the renderer is busy, and ta_busy while the
     * tile accelerator is */
    KMDWORD render_busy;
    KMDWORD ta_busy;
    unsigned char unk_210[8];
    /* each field's display read start, as an offset from the frame buffer's
     * start */
    KMINT32 field_offset[2];
    unsigned char unk_220[4];
    KMDWORD render_timeout;
    KMDWORD vertex_timeout;
    KMDWORD vsync_timeout;
    /* each event's callback, by its _CALLBACK index */
    struct kmi_callback callback[CALLBACKS];
    unsigned char unk_278[4];
    /* the stack pointer, as kmRenderTexture stores it when it returns
     * KMSTATUS_SUCCESS. nothing reads it */
    KMDWORD stack_pointer;
    unsigned char unk_280[0x20];
    KMBOOLEAN display_changed;
    KMDWORD unk_2a4;
    /* a bit for each callback the interrupt handler is to run, by its index
     * in callback */
    KMDWORD callback_pending;
    /* the values Kamui writes to the chip's frame buffer, sync and video output
     * registers */
    KMDWORD fb_clip_x;
    KMDWORD fb_clip_y;
    KMDWORD unk_2b4;
    KMDWORD fb_read_size;
    KMDWORD fb_write_stride;
    KMDWORD fb_read_control;
    KMDWORD fb_write_control;
    KMDWORD fb_read_start1;
    KMDWORD fb_read_start2;
    unsigned char unk_2d0[8];
    KMDWORD sync_control;
    KMDWORD hblank_interrupt;
    KMDWORD vblank_interrupt;
    KMDWORD hblank;
    KMDWORD sync_load;
    KMDWORD vblank;
    KMDWORD sync_width;
    KMDWORD y_coefficients;
    KMDWORD scaler_control;
    KMDWORD video_control;
    KMDWORD video_start_x;
    KMDWORD video_start_y;
    unsigned char unk_308[4];
    KMDWORD feed_config;
    /* the lines where the picture ends and starts, and its line count: 480 on
     * VGA and otherwise 240. KAMUI_111's extended PAL modes have their own
     * counts */
    KMDWORD picture_end;
    KMDWORD picture_start;
    KMDWORD picture_lines;
    unsigned char unk_31c[0x10];
    /* each frame buffer's start, as the frame buffer start registers take it */
    KMDWORD fb_start[2];
    KMDWORD unk_334[2];
    KMDWORD latency_model; /* a KMLATENCYMODEL */
    unsigned char unk_340[4];
    /* each frame slot's SLOT_ state. a slot's bank of the tile accelerator is
     * its number & 1 */
    KMINT32 slot_state[KMI_SLOTS];
    /* the slot whose lists are being written */
    KMINT32 write_slot;
    /* the slot the renderer draws */
    KMINT32 render_slot;
    /* the slot whose lists the tile accelerator takes */
    KMINT32 ta_slot;
    /* a bit for each list the tile accelerator is given, by ListType */
    KMDWORD lists_sent;
    /* a bit for each list the tile accelerator has finished, by ListType */
    KMDWORD lists_done;
    /* the vertical blanks the interrupt handler has counted since a wait last
     * cleared the count */
    KMDWORD vsync_count;
    /* set until the interrupt handler next moves the slots on at a vertical
     * blank. kmFlipFrameBuffer waits while it is set */
    KMINT32 flip_pending;
    /* nonzero while a frame renders into a texture */
    KMDWORD texture_render;
    /* set when the tile accelerator is handed the write slot, by
     * kmFlipFrameBuffer after kmRenderDirect or by kmRenderTextureDirect.
     * kmRenderDirect and kmiInitInterrupt clear it. the interrupt handler holds
     * every slot while it is set */
    KMDWORD slots_held;
    /* each list's start in each slot, by ListType and then slot. word holds the
     * same 20 starts in one array: word[list * KMI_SLOTS + slot] is
     * row[list][slot] */
    union {
        PKMDWORD row[KMI_LISTS][KMI_SLOTS];
        PKMDWORD word[20];
    } list_start;
    /* each list's size in bytes in each slot, by ListType and then slot */
    KMDWORD list_size[KMI_LISTS][KMI_SLOTS];
    KMDWORD vertex_buffer_model; /* a KMVERTEXBUFMODEL */
    KMDWORD vertex_buffer_list; /* vertex_buffer_model's ListType */
    KMDWORD flush_dma; /* the handle of kmFlushVertexBuffer's last transfer */
    /* the handle of kmiCopyToFrameBuffer's last transfer by DMA */
    KMINT32 frame_dma;
    /* 1 to have kmiCopyToFrameBuffer wait for each such transfer to finish */
    KMINT32 frame_dma_wait;
    /* common_modifier is 1 to send common_modifier_size bytes from
     * common_modifier_data to the tile accelerator ahead of each modifier list.
     * Kamui writes the list's type into the buffer's first word */
    KMBOOLEAN common_modifier;
    PKMDWORD common_modifier_data;
    KMDWORD common_modifier_size;
    KMDWORD vertex_base;
    KMDWORD vertex_size;
    KMDWORD unk_440;
    /* the bytes at each bank's start set apart for its ISP parameters, three
     * quarters of ta_buffer_size */
    KMDWORD isp_bytes;
    KMDWORD unk_448;
    KMDWORD unk_44c;
    /* the bytes of each of the tile accelerator's two buffers */
    KMDWORD ta_buffer_size;
    /* the frame's size in tiles of 32 by 32 pixels */
    KMDWORD tiles_x;
    KMDWORD tiles_y;
    /* set on a chip with KMI_CAP_TWO_ENTRIES when three lists all have object
     * pointer blocks. the three are the opaque modifier, translucent and
     * punch-through lists. each tile then takes four region array entries, and
     * the tile's second entry draws the dummy translucent object. that object
     * is one triangle, which kmiCreateRegionArray writes past the bank's region
     * array */
    KMDWORD dummy_translucent;
    KMDWORD lists_used; /* a bit for each list in use, by ListType */
    struct kmi_ta_bank ta_bank[2];
    /* set when the tile accelerator allocates object pointer blocks downward,
     * from just below each bank's region array toward its ISP parameters */
    KMDWORD opb_downward;
    /* the five fields below hold each list's object pointer block size, one
     * field per list in ListType order. each is a 2-bit code. 0 gives the list
     * no blocks. 1, 2 and 3 give it blocks of 8, 16 and 32 words */
    KMDWORD opaque_opb;
    KMDWORD opaque_modifier_opb;
    KMDWORD translucent_opb;
    KMDWORD translucent_modifier_opb;
    KMDWORD punchthrough_opb;
    /* each list's vertex buffer bytes, by ListType */
    KMDWORD list_limit[KMI_LISTS];
#ifdef KAMUI_111
    /* the heights an extended-height PAL mode can take, in lines.
     * kmiInitializeDriver sets them from 496 to 560 */
    KMINT32 pal_heights[5];
    /* 1 has a display mode change skip its wait for the scan line to come
     * round. kmfSetNoWaitVSyncAtDisplayModeChange sets it */
    KMBOOLEAN no_wait_vsync;
#endif
};
/* volatile: the interrupt handler changes fields that other functions wait on,
 * such as flip_pending, ta_busy and render_busy */
extern volatile struct kmi_device_extension kmiDeviceExtension;
/* run the wait-vsync callback with its argument */
#define RUN_WAIT_VSYNC()                                                       \
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function(                 \
        kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument)
/* the device record kmiInitializeDriver selects, which is kmiDeviceExtension.
 * it is null before kmiInitializeDriver and after kmiReleaseHardware */
extern volatile struct kmi_device_extension *volatile kmiHardwareResource;

/* 1 on VGA, else 0 */
#define VGA_MODE ((kmiDeviceExtension.display_mode & KM_VGA) == KM_VGA ? 1 : 0)
/* 1 when the screen is sent as two fields, else 0 */
#define TWO_FIELDS                                                             \
    ((kmiDeviceExtension.display_mode & KM_VGA) == KM_VGA ? 0                  \
     : (kmiDeviceExtension.display_mode &                                      \
        (KM_DSPMODE_INTERLACE | KM_DSPMODE_PSEUDONONINTERLACE |                \
         KM_DSPMODE_HEIGHT_480))                                               \
         ? 1                                                                   \
         : 0)
/* 1 for a 480-line mode that isn't VGA, interlaced or pseudo non-interlaced,
 * else 0. the flicker filter halves such a mode's lines */
#define FLICKER_FREE                                                           \
    ((kmiDeviceExtension.display_mode & KM_VGA) == KM_VGA ? 0                  \
     : (kmiDeviceExtension.display_mode &                                      \
        (KM_DSPMODE_INTERLACE | KM_DSPMODE_PSEUDONONINTERLACE |                \
         KM_DSPMODE_HEIGHT_480)) == KM_DSPMODE_HEIGHT_480                      \
         ? 1                                                                   \
         : 0)

/* the system bus's revision register */
#define BUS_REVISION (*(KMDWORD *)0xa05f689c)

void kmiInitCallback(void);
/* with interrupts masked, give device's callback slot, a _CALLBACK index,
 * callback and argument. a null callback gives the slot its default handler
 * instead, and leaves the slot's argument as it was. the exception is
 * KAMUI_111's PAL_EXT_CALLBACK, which a null callback leaves as it was */
void kmiRegisterCallback(volatile struct kmi_device_extension *device,
                         KMINT32 slot, PKMCALLBACKFUNC callback,
                         void *argument);
/* kmiEnableVSyncInterrupt and kmiEnableHSyncInterrupt write no register,
 * whatever enable is. each returns TRUE */
KMINT32 kmiEnableVSyncInterrupt(KMBOOLEAN enable);
KMINT32 kmiEnableHSyncInterrupt(KMBOOLEAN enable);

/* write and read a video chip register by its offset */
KMINT32 kmiWriteRegister(KMDWORD reg, KMDWORD value);
KMDWORD kmiReadRegister(KMDWORD reg);
/* the bits of the video chip's soft reset register. each holds its unit in
 * reset while it is set */
#define RESET_TA 1
#define RESET_RENDERER 2
#define RESET_SDRAM 4
/* the TA_LIST_INIT value that starts the lists afresh */
#define INIT_LISTS 0x80000000
/* FB_CLIP_X's and FB_CLIP_Y's maximum, from bit 16, above the minimum */
#define CLIP_MAX_SHIFT 16
/* VIDEO_START_Y's second field, from bit 16 */
#define SECOND_FIELD_SHIFT 16
/* TEXTURE_CONTROL's stride field: the width of every stride texture, in units
 * of 32 texels. STRIDE_SHIFT turns a width in texels into those units */
#define STRIDE 0x1f
#define STRIDE_SHIFT 5
/* FB_READ_CONTROL's bit for the full-rate pixel clock, and its position. VGA
 * output sets it, and TV output clears it */
#define FB_READ_FULL_CLOCK 0x00800000
#define FB_READ_FULL_CLOCK_SHIFT 23
/* copy size / 4 longs from src to dst. dst and src must be 4-byte aligned,
 * and size at least 4 */
void kmiMemCopy4(void *dst, void *src, KMDWORD size);
/* kmiCopyToPVRMemory copies size / 4 longs with kmiMemCopy4 from src into video
 * memory, at offset dst in the 32-bit view. kmiCopyFromPVRMemory copies them
 * out of video memory, from offset src, into dst */
KMINT32 kmiCopyToPVRMemory(void *dst, void *src, KMDWORD size);
KMINT32 kmiCopyFromPVRMemory(void *dst, void *src, KMDWORD size);
/* copy size / 4 longs from src into video memory, at offset in the 64-bit view.
 * DMA moves the whole 32-byte blocks, but only from a 32-byte aligned offset
 * and src. it also needs an interrupt mask of 0. frame_dma then holds the
 * transfer's handle, and kmiMemCopy4 copies the bytes left over. with
 * frame_dma_wait 1, the call waits for the DMA to finish. otherwise kmiMemCopy4
 * copies everything. kmiCopyToFrameBuffer returns TRUE */
KMINT32 kmiCopyToFrameBuffer(KMDWORD offset, KMDWORD *src, KMDWORD size);
/* copy size / 4 longs out of video memory at offset in the 64-bit view into
 * dst. kmiPurgeMemory then writes dst's dirty cache lines back.
 * kmiCopyFromFrameBuffer returns TRUE */
/* @bug for a dst that doesn't start a cache line, kmiPurgeMemory can miss the
 * line of dst's last byte */
KMINT32 kmiCopyFromFrameBuffer(KMDWORD *dst, KMDWORD offset, KMDWORD size);
/* read a setting from the fixed profile, which no file backs. it returns
 * fallback for any section but HARDWARE, and 0 for HARDWARE's EnableTexture16MB
 * key */
/* @bug for any other HARDWARE key, it returns a value nothing has set. the port
 * returns fallback for it */
KMINT32 kmiGetProfileInt(const char *section, const char *key,
                         KMINT32 fallback);
/* reset the video chip's tile accelerator and renderer */
void kmiResetBoard(void);
/* reset the slots, then wait for the renderer to finish, and under
 * KM_LATENCYMODEL_3V for the tile accelerator too. each wait runs the
 * wait-vsync callback for at most 10 vertical blanks. then mark both idle */
void kmiDiscardRenderPipeline(void);
/* set DMA channel 2 up, aim both store queues at area 4, and empty both
 * request queues */
void kmiInitializeDMA(void);
/* the bytes DMA channel 2 moves at a time */
#define TRANSFER_UNIT 32
/* kmiDMAtoTARequest's results */
#define DMA_QUEUED 0
#define DMA_QUEUE_FULL 0x100
#define DMA_EMPTY 0x103
/* kmiDMAtoTARequest's flags */
#define DMA_CYCLE_STEAL 4 /* cycle steal mode, rather than burst */
#define DMA_SECOND_QUEUE 8 /* the second queue, rather than the first */
#define DMA_SOURCE_UP 0x10 /* a source address that increments */
/* queue a DMA transfer of length bytes from source to target. the source is
 * rounded up to a multiple of TRANSFER_UNIT, and so is length.
 * DMA_SECOND_QUEUE in flags picks the second queue rather than the first. the
 * transfer starts at once when no queued transfer is running.
 *
 * it returns DMA_EMPTY for a length of 0, and DMA_QUEUE_FULL when the queue's
 * next slot is busy. otherwise *handle gets the address of the request's
 * handle, and it returns DMA_QUEUED */
KMSTATUS kmiDMAtoTARequest(KMDWORD target, const KMDWORD *source,
                           KMDWORD length, KMDWORD flags, KMDWORD **handle);
/* TRUE unless a transfer with handle is waiting or running */
KMBOOLEAN kmiQueryFinishDMA(KMDWORD handle);
/* wait until no transfer with handle is waiting or running. it returns TRUE */
KMBOOLEAN kmiWaitForFinishDMA(KMDWORD handle);
/* stop channel 2's transfer, reset the tile accelerator and empty both queues.
 * it returns 0 */
/* @bug the reset records the transfer started last as one in queue 7, past
 * the two queues. until a queued transfer starts, kmiDMAtoTARequest reads that
 * transfer's state from a word past both queues. it starts no transfer while
 * either of the word's low two bits is set. kmiExecuteDMAChain clears both */
KMINT32 kmiDMAHazardReset(void);
/* mark the request started last finished, and start the next waiting one, from
 * the first queue before the second. it returns TRUE when a request starts, and
 * else FALSE */
KMBOOLEAN kmiExecuteDMAChain(void);
/* kmiInitPAL, kmiInitNTSC and kmiInitVGA each set the video chip's timing up
 * for their video output */
void kmiInitPAL(void);
void kmiInitNTSC(void);
void kmiInitVGA(void);
/* compute kmiDeviceExtension's frame buffer fields for a width by height
 * display at bpp. kmiFBControl writes no register: it records the frame buffer
 * register values for display_mode. it also records field_offset, and the
 * frame's size in pixels and in tiles. skip_lines becomes 0, and level_adjust
 * KM_LEVEL_ADJUST_NORMAL. interlace sends the frame as two fields. with
 * anti_alias, the frame renders twice as wide, for the scaler to halve. a
 * height of 240 then renders as 480. anti_alias also sets OPTION_BY_COLUMNS in
 * ta_options. kmiFBControl returns 0 */
KMINT32 kmiFBControl(KMINT32 width, KMINT32 height, KMBPPMODE bpp,
                     KMINT32 interlace, KMBOOLEAN dither, KMBOOLEAN anti_alias);
/* the vertex types' count: a VertexType is 0 to KMI_VERTEX_TYPES - 1 */
#define KMI_VERTEX_TYPES 18
/* the background plane's packet writers, indexed by vertex type. each takes
 * three vertices */
extern KMSTATUS (*kmiBackGroundPlaneFuncs[KMI_VERTEX_TYPES])(void *pVertex[3]);
/* the bits of Kamui's configuration flag word. each marks one kind of request
 * the staged calls record in kmiSystemConfig. KMI_CONFIG_VERTEX_BUFFER marks
 * kmCreateVertexBuffer's or kmCreateTABuffer's request. KMI_CONFIG_FRAME_BUFFER
 * marks kmCreateFrameBufferSurface's, and KMI_CONFIG_ACTIVATE
 * kmActivateFrameBuffer's. KMI_CONFIG_ALL is all three. once the configuration
 * is made, the word is KMI_CONFIGURED alone */
#define KMI_CONFIG_VERTEX_BUFFER 0x100
#define KMI_CONFIG_FRAME_BUFFER 0x200
#define KMI_CONFIG_ACTIVATE 0x800
#define KMI_CONFIG_ALL 0xb00
#define KMI_CONFIGURED 0x80000000
/* kmiAddSysConfigFlag adds flag to Kamui's configuration flag word, and
 * kmiSetSysConfigFlag sets the word to flag. each returns the word, as
 * kmiGetSysConfigFlag does */
KMDWORD kmiAddSysConfigFlag(KMDWORD flag);
KMDWORD kmiSetSysConfigFlag(KMDWORD flag);
KMDWORD kmiGetSysConfigFlag(void);

/* a frame buffer surface asked for, by kmCreateFrameBufferSurface or
 * kmSetSystemConfiguration */
struct kmi_frame_request {
    PKMSURFACEDESC surface;
    KMINT32 width;
    KMINT32 height;
    KMBOOLEAN clear;
};

/* kmi_system_config.buffer_mode's values, one for each call that asks for
 * vertex buffers */
#define KMI_BUFFERS_MADE 0 /* kmSetSystemConfiguration, which makes them */
#define KMI_BUFFERS_VERTEX 1 /* kmCreateVertexBuffer */
#define KMI_BUFFERS_TA 2 /* kmCreateTABuffer */

/* the requests recorded for the configuration, and the sizes worked out from
 * them */
struct kmi_system_config {
    PKMVERTEXBUFFDESC buffer;
    /* each list's vertex buffer words */
    KMDWORD opaque;
    KMDWORD opaque_modifier;
    KMDWORD translucent;
    KMDWORD translucent_modifier;
    KMDWORD punchthrough;
    KMBOOLEAN strip_buffer;
    struct kmi_frame_request request[2];
    PKMSURFACEDESC front;
    PKMSURFACEDESC back;
    KMBOOLEAN wait_vsync;
    KMINT32 width;
    KMINT32 height;
    KMINT32 bytes_per_pixel;
    /* which call last asked for vertex buffers, a KMI_BUFFERS_ value. while it
     * isn't KMI_BUFFERS_MADE, each frame buffer request computes the display
     * size again */
    KMINT32 buffer_mode;
    /* the bytes of each of the tile accelerator's two buffers, or
     * kmCreateTABuffer's TABuffer while its request waits */
    KMDWORD ta_buffer_size;
    KMDWORD texture_size;
    KMDWORD frame_buffer_size;
    /* the bytes the region array and the object pointer blocks take */
    KMDWORD region_opb_size;
};
extern struct kmi_system_config kmiSystemConfig;
/* make the configuration kmiSystemConfig records. the configuration flag word
 * must be KMI_CONFIGURED, and buffer_mode must be kmiSystemConfig.buffer_mode.
 * KMI_BUFFERS_VERTEX makes kmCreateVertexBuffer's buffers, and KMI_BUFFERS_TA
 * kmCreateTABuffer's. KMI_BUFFERS_MADE makes none, since
 * kmSetSystemConfiguration has made them. kmiAllocSysConfig then allocates the
 * two frame buffer requests' surfaces, and activates them. when both requests
 * name one surface, it is allocated once.
 *
 * under KM_LATENCYMODEL_2V, or with the lists going straight to the tile
 * accelerator, ta_slot becomes the write slot. kmiAllocSysConfig then sets
 * flip_pending too. it resets the tile accelerator for the write slot's bank.
 * it returns the status of the first call that fails, and else
 * KMSTATUS_SUCCESS */
KMSTATUS kmiAllocSysConfig(KMDWORD buffer_mode);
/* compute the display width and height into kmiSystemConfig, and the bytes a
 * frame takes at bpp. bpp is a KMBPPMODE, or DISPLAY_BPP for the display's own.
 * a strip buffer's height is rounded up to 32 lines, and its strip size also
 * goes into the frame buffer read control */
void kmiGetDisplayData(KMDWORD bpp, KMDWORD strip_buffer, KMDWORD height);
#define DISPLAY_BPP 0xff
/* allocate a frame buffer of size bytes, rounded up to a multiple of 32, for
 * surface. kmiFBalloc allocates frame buffers two at a time, interleaved a long
 * at a time in one block. surface gets the first, and the second waits. the
 * next call of that size takes the waiting buffer, and allocates nothing. a
 * chip with KMI_CAP_BALANCE_BANKS takes the block from the bank with more free
 * bytes. on a tie, and on any other chip, it comes from bank 0.
 *
 * pSurface gets the buffer's offset in the 32-bit view, and dwFrameBufferSize
 * the rounded size. kmiFBfreeEx takes such an offset, and kmiFBfree does not.
 * kmiFBalloc returns KMSTATUS_NOT_ENOUGH_MEMORY when no free block is large
 * enough or no block record is left. otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmiFBalloc(KMINT32 size, KMSURFACEDESC *surface);
/* allocate size bytes of texture memory for surface, and store their offset in
 * its pSurface. kmiTXalloc takes them from the bank whose largest free or idle
 * block is larger. on a tie it takes them from bank 0. on a chip without
 * KMI_CAP_BALANCE_BANKS, it always takes them from bank 1. kmiABSalloc
 * allocates at the offset pSurface already holds. surface must stay valid until
 * it is freed, since kmiFBGarbageCollect updates its pSurface. both return
 * KMSTATUS_NOT_ENOUGH_MEMORY when no free block holds the texture or no block
 * record is left. otherwise they return KMSTATUS_SUCCESS */
KMSTATUS kmiTXalloc(KMINT32 size, KMSURFACEDESC *surface);
KMSTATUS kmiABSalloc(KMINT32 size, KMSURFACEDESC *surface);
/* give a small VQ texture a slot in a page of its shape. the slot's offset goes
 * in surface's pSurface. USize must be 8, 16, 32 or 64. kmiVQalloc takes a free
 * slot in a page of the shape when one has it. otherwise it allocates a new
 * page, from the bank kmiTXalloc would choose. surface must stay valid until it
 * is freed, since kmiFBGarbageCollect updates its pSurface. kmiVQalloc returns
 * KMSTATUS_NOT_ENOUGH_MEMORY when no page record is left or no free block holds
 * a new page. otherwise it returns KMSTATUS_SUCCESS */
/* @bug a new page that finds no free block returns its record to the pool, but
 * the record stays on the list of VQ pages. a later kmiVQalloc can give a
 * texture a slot in that page, at an offset no block holds. it can also take
 * the record again and push it a second time, which joins the list into a
 * loop. kmiFBreset and kmiFBgetfreemem then never return. kmiVQalloc and
 * kmiVQFBfree never return when their search of the loop finds nothing */
KMSTATUS kmiVQalloc(KMSURFACEDESC *surface);
/* free the block at offset, an offset in the 64-bit view. a paired block goes
 * idle instead while its twin is live. once the twin is idle too, both are
 * freed. kmiFBfree returns KMSTATUS_INVALID_ADDRESS when no block starts at
 * offset, and else KMSTATUS_SUCCESS */
KMSTATUS kmiFBfree(KMINT32 offset);
/* free a small VQ texture's slot, and its page once the page is empty. USize
 * must be 8, 16, 32 or 64. kmiVQFBfree returns KMSTATUS_INVALID_ADDRESS when no
 * slot is at the surface's pSurface. where kmiFBfree can't free the page,
 * kmiVQFBfree returns kmiFBfree's status. otherwise it returns
 * KMSTATUS_SUCCESS */
KMSTATUS kmiVQFBfree(KMSURFACEDESC *surface);
/* store in *bank0 and *bank1 the free bytes in each bank of video memory, idle
 * blocks included. store in *vq the free bytes in the VQ pages' slots, and in
 * *largest the bytes of the largest free or idle block. it returns
 * KMSTATUS_SUCCESS */
KMSTATUS kmiFBgetfreemem(KMINT32 *bank0, KMINT32 *bank1, KMINT32 *vq,
                         KMINT32 *largest);
/* sort every video memory list by offset */
KMSTATUS kmiFBSortQueue(void);
/* move each bank's unpaired textures and VQ pages down over the free space
 * below them. each surface moved gets its new offset in pSurface. every video
 * memory list must be sorted by offset, as kmiFBSortQueue leaves it. on an
 * unsorted list, kmiFBGarbageCollect can loop forever. a free block whose
 * offset isn't a multiple of 32 is first split in two. the split takes a block
 * record from a pool of 4096. kmiFBGarbageCollect returns
 * KMSTATUS_NOT_ENOUGH_MEMORY, with the compaction stopped, when the pool is
 * empty. otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmiFBGarbageCollect(void);
/* write the operand cache line that holds addr back to memory if it is
 * dirty. the line stays valid */
void kmiPurgeCache(void *addr);
/* run the callback at event, a _CALLBACK index, with that slot's argument */
void kmiDefaultInterruptHandler(KMINT32 event);
/* call function with argument, with FPSCR's SZ bit clear. FPSCR and FR0 to FR15
 * are kept for the caller. function must return with FPSCR's SZ and FR bits as
 * it got them */
void kmiExCallBackFunc(PKMCALLBACKFUNC function, void *argument);
/* install handler for interrupt level 6 with interrupts masked, clear the
 * pending interrupts, and enable the video chip's interrupts on level 6 */
void kmiRegisterPhIntHandler(KMINT32 (*handler)(void));
/* write bank's region array, an entry for each tile of a width by height frame.
 * width and height must be kmiDeviceExtension's tiles_x and tiles_y. an entry
 * takes 24 bytes. it holds a control word, then for each list the address of
 * the tile's object pointer blocks. order lists the tiles BY_COLUMNS or
 * BY_ROWS, and must be one of the two. index counts whole arrays of
 * 24 * width * height bytes. the array starts that many arrays past the bank's
 * region_base.
 *
 * on a chip with KMI_CAP_TWO_ENTRIES, each tile takes two entries, or four with
 * dummy_translucent set. with four, kmiCreateRegionArray also writes the dummy
 * translucent object. the object goes 4 * 24 * width * height bytes past
 * region_base, after the array. kmiCreateRegionArray first sets the tile
 * accelerator up for bank, unless ta_busy is set */
void kmiCreateRegionArray(KMDWORD width, KMDWORD height, KMDWORD index,
                          KMINT32 unused, KMINT32 bank, KMDWORD order);
/* kmiCreateRegionArray's orders, which list the tiles by columns or by rows */
#define BY_COLUMNS 0
#define BY_ROWS 1

/* what Kamui records of its frame slots. times are in ticks of the CPU's timer
 * 0, which counts down. kmistat.h declares the one instance,
 * kmiIntStatisticData */
struct kmi_interrupt_statistics {
    /* render_wait counts the checks that have found the running render
     * unfinished, against render_timeout. ta_wait counts those that have found
     * the running transfer to the tile accelerator unfinished, against
     * vertex_timeout */
    KMDWORD render_wait;
    KMDWORD ta_wait;
    /* renders and transfers stopped unfinished */
    KMDWORD render_timeouts;
    KMDWORD ta_timeouts;
    /* ol_overflow_wait and isp_overflow_wait count the object list and ISP
     * parameter overflows met while opb_downward is 1. each starts over when
     * the handler finds room in a bank to grow its area */
    KMDWORD ol_overflow_wait;
    KMDWORD isp_overflow_wait;
    /* the checks that have found a render into a texture unfinished */
    KMDWORD hold_wait;
    /* object list and ISP parameter overflows */
    KMDWORD ol_overflows;
    KMDWORD isp_overflows;
    /* each bank's TA_ISP_CURRENT when the tile accelerator last finished it */
    KMDWORD isp_current[2];
    /* each list's largest size, by ListType */
    KMDWORD list_max[KMI_LISTS];
    /* render_start holds the timer at the running render's start, and
     * render_time the last finished render's ticks. ta_start and ta_time hold
     * the same for the transfer to the tile accelerator */
    KMDWORD render_start;
    KMDWORD render_time;
    KMDWORD ta_start;
    KMDWORD ta_time;
#ifdef NONMATCHING
    /* running totals: blanks counts the vertical blanks, and shown the rendered
     * frames shown. kmiDeviceExtension.vsync_count can't serve, since each flip
     * starts it over. only a build with DREAMCAST defined counts them */
    KMDWORD blanks, shown;
#endif
};
extern struct kmi_version_info kmiVersionInfo;
KMSTATUS kmiInitTimer(void);
/* select kmiDeviceExtension as the device record, clearing it, when no record
 * is selected. then reset the record's driver state, taking settings from the
 * fixed profile */
void kmiInitializeDriver(void);
/* unload the selected device and clear its handle */
void kmiReleaseHardware(void);
/* call the handler in FATAL_ERROR_CALLBACK with code instead of the slot's
 * registered argument. the slot must have a handler */
void kmiFatalErrorEntry(KMDWORD code);
/* kmiFatalErrorEntry's codes */
/* a vertical blank found the DMA queue full as it handed a slot's lists to the
 * tile accelerator */
#define KMI_FATAL_DMA_QUEUE_FULL 1
/* kmRender or kmRenderTexture found a list past its list_limit */
#define KMI_FATAL_LIST_LIMIT 2
/* an ISP parameter or object list overflow found a bank with no room to grow */
#define KMI_FATAL_NO_ROOM 3
/* kmFlipFrameBuffer's wait for the flip ran out */
#define KMI_FATAL_FLIP_TIMEOUT 4
/* busy wait for seconds * 2000 loop passes, truncated to an integer. seconds
 * must be nonnegative, and small enough that the count fits a KMINT32 */
void kmiWaitAccurate(KMFLOAT seconds);
KMINT32 kmiVerifyWriteRegister(KMDWORD reg, KMDWORD data);

void kmiInitRenderer(void);
/* set kmiDeviceExtension's core and feed_config from the video chip's ID and
 * revision, and its capabilities from BUS_REVISION. then give the chip's
 * registers their first values, and clear video memory. video_mode must be set
 * first, since the frame buffer read control's first value depends on it.
 * kmiInitializeDevice returns TRUE on core 6. on any other core it loops
 * forever, before it sets the chip's parameter configuration */
KMINT32 kmiInitializeDevice(void);
/* write 0xff07 to the fog density register, and 0x007f7f7f to both fog colors.
 * then fill the fog table with a ramp down from 0xff. entry i holds 0xff - i in
 * its high byte. its low byte holds 0xfe - i, the next entry's high byte */
void kmiInitializeFog(void);
void kmiUnloadDevice(void);
/* install kmiInterruptHandlerSH and clear the pending callbacks, the render
 * into a texture, and kmiIntStatisticData's counts and list maxima */
void kmiInitInterrupt(void);
#ifdef DREAMCAST
/* forget the early check the interrupt handler owes a slot it found busy.
 * njSetWaitVsyncCount calls it, with interrupts masked, when its count
 * changes */
void kmiClearVsyncRetry(void);
#endif
/* the handler kmiInitInterrupt installs: act on the video chip's pending
 * interrupts and errors, clearing each it acts on, then run the callbacks they
 * leave pending. it returns 0 */
KMINT32 kmiInterruptHandlerSH(void);
void kmiModuleInitialize(void);
/* write the background plane's packet Kamui starts with: three opaque black
 * vertices at a depth of 0.00001. they lie at (2, 260), (150, 2)
 * and (560, 260). each vertex holds only its color after x, y and z, so
 * background_skip's count is 1. background_depth takes the depth, and
 * background_size is not written. it returns KMSTATUS_SUCCESS */
KMSTATUS kmiInitializeBackGroundPlane(void);
/* reset the video memory allocator. every block and VQ page goes back to its
 * pool, and each bank becomes one free block. kmiFBinit also clears the texture
 * control register. video memory's 64-bit view holds two banks of 4 MB, bank 0
 * first. while KM_TEXTURE_ONE_BANK is 1, it holds one bank of 8 MB instead. an
 * EnableTexture16MB key of 1 would give 8 MB banks, or one of 16 MB. the fixed
 * profile gives 0. kmiFBinit returns KMSTATUS_NOT_ENOUGH_MEMORY when a free
 * block's record can't be had, and else KMSTATUS_SUCCESS */
KMSTATUS kmiFBinit(void);
/* reset the tile accelerator and call kmiInitializeDMA. then start ta_bank[0] 4
 * MB into video memory and ta_bank[1] at 0, and set opb_downward to 1.
 * kmiInitializeTA also sets unk_440 to 8 MB, and unk_448 and unk_44c to 6 MB.
 * nothing else reads those three fields */
void kmiInitializeTA(void);
/* reset the tile accelerator */
void kmiResetTA(void);
void kmiInitializeHardware(void);
/* kmiSetTAEnvironment is passed ta_layout's starts in units of
 * 1 << TA_UNIT_SHIFT bytes, 128 */
#define TA_UNIT_SHIFT 7
/* lay both banks of the tile accelerator out by options, and keep options in
 * ta_options. options' bits are OPTION_BY_COLUMNS, OPB_DOWNWARD and the
 * OPB_SHIFT codes below. each bank takes ta_buffer_size bytes from its start.
 * kmiSetTAEnvironment then writes bank 0's region array, and then bank 1's.
 * each write sets the tile accelerator up for its bank, unless ta_busy is set.
 * with ta_busy clear, the call leaves the tile accelerator set up for bank 1,
 * the last written. region_array, object_list, isp_params, tsp_params and unk
 * go unread */
void kmiSetTAEnvironment(KMDWORD region_array, KMDWORD object_list,
                         KMDWORD isp_params, KMDWORD tsp_params,
                         KMDWORD options, KMDWORD unk);
/* kmiSetTAEnvironment's options. OPTION_BY_COLUMNS lists the tiles by columns
 * rather than rows. OPB_DOWNWARD sets opb_downward. OPB_SHIFT(list) is the
 * shift of a list's object pointer block size code, two bits, by ListType */
#define OPTION_BY_COLUMNS 1
#define OPB_DOWNWARD_SHIFT 16
#define OPB_DOWNWARD (1UL << OPB_DOWNWARD_SHIFT)
#define OPB_SHIFT(list) (17 + (2 * (list)))

/* the global parameter as written to a list. data holds the words the header's
 * type adds */
struct kmi_global_parameter {
    KMDWORD control;
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD data[12];
};
extern struct kmi_global_parameter kmiGlobalWork[1];

/* the vertex buffer's globals. SHC lays bss out in the order names are first
 * declared, so these declarations keep their order. a reordered one would move
 * the variables, and the bytes that address them */
extern KMCURRENTLISTSTATE kmiCurrentListState;
/* the current bank's list bases, by ListType */
extern PKMDWORD *kmiVertexBuff;
/* each list's write pointer, by ListType, and the address of the one a write
 * goes through */
extern PKMDWORD *kmiCurrentVertexBuff;
extern PKMDWORD *kmiDstVertexBuffer;
/* each bank's row of kmi_list_bases, which a descriptor's ppBuffer gets */
extern PKMDWORD *kmi_banks[2];
/* a bank's list bases, by ListType */
struct kmi_list_bases {
    PKMDWORD opaque;
    PKMDWORD opaque_modifier;
    PKMDWORD translucent;
    PKMDWORD translucent_modifier;
    PKMDWORD punchthrough;
};
/* each bank's list bases. kmvtxbuf_kamui_lib.c defines KMI_LIST_BASE_RECORDS
 * and holds them as records. every other source sees them as rows of an
 * array */
#ifdef KMI_LIST_BASE_RECORDS
extern struct kmi_list_bases kmi_list_bases[2];
#else
extern PKMDWORD kmi_list_bases[2][KMI_LISTS];
#endif
/* the write pointers kmiCurrentVertexBuff and a descriptor's pCurrentPtr point
 * at */
extern PKMDWORD kmi_write_pointers[KMI_LISTS];
/* where each list starts in the current bank */
extern PKMDWORD kmi_list_starts[KMI_LISTS];
/* the current list's ListType, which building the global parameter sets and
 * copies into kmiCurrentListState */
extern KMDWORD kmiCurrentListType;
/* a polygon header that opens a list, with the list's ListType in its control
 * word */
struct list_header {
    KMDWORD control;
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD data[4];
};
#define LIST_HEADER_WORDS (sizeof(struct list_header) / sizeof(KMDWORD))
/* a polygon header and the triangle it opens, as kmiDummyOpaque holds them */
struct dummy_polygon {
    struct list_header header;
    KMVERTEX1 vertex[3];
};
/* make bank the current one, or bank 0 under KM_LATENCYMODEL_2V, and start
 * each list over past its header */
void kmiFlipVertexBuffer(KMDWORD bank);
/* the TSP word's size code for a texture side: 0 for 8, up to 7 for 1024. any
 * other size is returned as it is */
KMDWORD kmiConvertUVnum(KMDWORD size);
/* build the global parameter from the current polygon header */
void kmiCreateGlobalParameter(void);
/* copy kmiGlobalNum words of the global parameter into the current list with
 * kmiMemCopy8, and advance its write pointer. kmiPutGlobalParam returns that
 * pointer's address. kmiGlobalNum must be set first, since it starts at 0.
 * given 0, kmiMemCopy8's count wraps at its first decrement. the copy then runs
 * for about 2^32 steps, past any buffer */
PKMDWORD *kmiPutGlobalParam(void);

#define KM_FOG_ENTRY 128

#endif
