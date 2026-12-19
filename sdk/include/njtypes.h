/* Ninja's types. include sg_xpt.h first, for the scalar types. this header
 * includes nothing and declares no global, so that njGlobal.c alone orders
 * Ninja's bss */
#ifndef NJTYPES_H
#define NJTYPES_H

typedef Sint32 Angle; /* an angle in 1/65536 turns */
typedef Float NJS_MATRIX[16];
typedef struct {
    Float x, y;
} NJS_POINT2;
typedef struct {
    Float x, y, z;
} NJS_POINT3, NJS_VECTOR;
typedef struct {
    Float a, r, g, b;
} NJS_ARGB;
#define FOG_TABLE_ENTRIES 128
typedef Float NJS_FOG_TABLE[FOG_TABLE_ENTRIES];

typedef struct {
    Sint16 u, v;
} NJS_TEX;
typedef struct {
    Uint8 b, g, r, a;
} NJS_BGRA;
typedef union {
    Uint32 color;
    NJS_TEX tex;
    NJS_BGRA argb;
} NJS_COLOR;
/* a texture coordinate pair packed in one word: u in the low half and v in the
 * high */
#define UV(u, v) ((Uint32)(Uint16)(u) | (Uint32)(Uint16)(v) << 16)

typedef struct {
    NJS_COLOR diffuse;
    NJS_COLOR specular;
    Float exponent;
    Uint32 attr_texId;
    Uint32 attrflags;
} NJS_MATERIAL;

typedef struct {
    Uint16 type_matId;
    Uint16 nbMesh;
    Sint16 *meshes;
    Uint32 *attrs;
    NJS_VECTOR *normals;
    NJS_COLOR *vertcolor;
    NJS_COLOR *vertuv;
} NJS_MESHSET;

#define NJD_MESHSET_3 0x0000
#define NJD_MESHSET_4 0x4000
#define NJD_MESHSET_N 0x8000
#define NJD_MESHSET_TRIMESH 0xc000
#define NJD_MESHSET_MASK 0xc000
#define NJD_TRIMESH_END 0x8000

typedef struct {
    NJS_POINT3 *points;
    NJS_VECTOR *normals;
    Sint32 nbPoint;
    NJS_MESHSET *meshsets;
    NJS_MATERIAL *mats;
    Uint16 nbMeshset;
    Uint16 nbMat;
    NJS_POINT3 center;
    Float r;
} NJS_MODEL;

typedef struct obj {
    Uint32 evalflags;
    NJS_MODEL *model;
    Float pos[3];
    Angle ang[3];
    Float scl[3];
    struct obj *child;
    struct obj *sibling;
} NJS_OBJECT;

/* evalflags bits. a UNIT_ bit leaves its part out of the node's matrix */
#define NJD_EVAL_UNIT_POS 0x01
#define NJD_EVAL_UNIT_ANG 0x02
#define NJD_EVAL_UNIT_SCL 0x04
#define NJD_EVAL_HIDE 0x08 /* hide the node's model */
#define NJD_EVAL_BREAK 0x10 /* skip the node's children */
#define NJD_EVAL_ZXY_ANG 0x20 /* turn as njRotateZXY does, not njRotateXYZ */
/* a motion has no record for the node */
#define NJD_EVAL_SKIP 0x40
/* a shape motion has no record for the node */
#define NJD_EVAL_SHAPE_SKIP 0x80
#define NJD_EVAL_CLIP                                                          \
    0x100 /* skip children when the transformed parent clips */

typedef struct {
    /* the nodes' records in order, each an NJS_MDATA of the factor count */
    void *mdata;
    Uint32 nbFrame;
    Uint16 type;
    /* the factor count, and the interpolation in the NJD_MTYPE_MASK bits */
    Uint16 inp_fn;
} NJS_MOTION;
/* NJS_MOTION type bits, one for each factor a motion holds. the factors come in
 * the order of the numbers in the names. a node's are its position, angles and
 * scale. a camera's are its position, its look, its roll and its angle of view.
 * a shape motion holds points under NJD_MTYPE_VERT_4 and normals under
 * NJD_MTYPE_NORM_5 */
#define NJD_MTYPE_POS_0 0x1
#define NJD_MTYPE_ANG_1 0x2
#define NJD_MTYPE_SCL_2 0x4
#define NJD_MTYPE_VEC_3 0x8
#define NJD_MTYPE_VERT_4 0x10
#define NJD_MTYPE_NORM_5 0x20
#define NJD_MTYPE_TARGET_3 0x40
#define NJD_MTYPE_ROLL_6 0x80
#define NJD_MTYPE_ANGLE_7 0x100
/* inp_fn's interpolation bits, all 0 for linear */
#define NJD_MTYPE_MASK 0xc0

/* a factor's keys, each the value the factor has at keyframe. an NJS_MKEY_P
 * points to a shape's points or normals */
typedef struct {
    Uint32 keyframe;
    Float key[3];
} NJS_MKEY_F;
typedef struct {
    Uint32 keyframe;
    Angle key[3];
} NJS_MKEY_A;
typedef struct {
    Uint32 keyframe;
    void *key;
} NJS_MKEY_P;

/* a node's record in a motion: each factor's keys, then each factor's key count
 */
typedef struct {
    void *p[1];
    Uint32 nb[1];
} NJS_MDATA1;
typedef struct {
    void *p[2];
    Uint32 nb[2];
} NJS_MDATA2;
typedef struct {
    void *p[3];
    Uint32 nb[3];
} NJS_MDATA3;
typedef struct {
    void *p[4];
    Uint32 nb[4];
} NJS_MDATA4;

typedef struct {
    NJS_OBJECT *object;
    NJS_MOTION *motion;
} NJS_ACTION;

typedef struct {
    NJS_MOTION *motion[2];
    Float frame[2];
} NJS_MOTION_LINK;
typedef struct {
    NJS_OBJECT *object;
    NJS_MOTION_LINK *motionlink;
} NJS_ACTION_LINK;

typedef struct {
    Float *pos;
    Angle *ang;
    Float *scl;
} NJS_MOTION_DATA;

typedef struct {
    void *filename;
    Uint32 attr;
    Uint32 texaddr;
} NJS_TEXNAME;
typedef struct {
    NJS_TEXNAME *textures;
    Uint32 nbTexture;
} NJS_TEXLIST;

typedef struct {
    Uint32 Type;
    Uint32 BitDepth;
    Uint32 PixelFormat;
    Uint32 nWidth;
    Uint32 nHeight;
    Uint32 TextureSize;
    Uint32 fSurfaceFlags;
    Uint32 *pSurface;
    Uint32 *pVirtual;
    Uint32 *pPhysical;
} NJS_TEXSURFACE;
/* a surface's Type holds Kamui's KM_SURFACETYPE_ value in its low half, which
 * kamui.h's SURFACE_TYPE_BITS masks. the high half, from bit 16 up, holds the
 * texture's NJD_TEXFMT_ format */
#define TEXSURFACE_FORMAT 0xffff0000
#define TEXSURFACE_FORMAT_SHIFT 16
typedef struct {
    void *texaddr;
    NJS_TEXSURFACE texsurface;
} NJS_TEXINFO;
typedef struct {
    Uint32 globalIndex;
    Uint32 bank;
    Uint32 tspparambuffer;
    Uint32 texparambuffer;
    Uint32 texaddr;
    NJS_TEXINFO texinfo;
    Uint16 count;
    Uint16 dummy;
} NJS_TEXMEMLIST;
/* texaddr bits of an NJS_TEXMEMLIST record. TEXMEM_CACHED: the texture cache
 * holds the texels. TEXMEM_LOADED: video memory holds them. njEntryTexMemList
 * starts a record's count at 1 under TEXMEM_UNK_4, as under TEXMEM_LOADED.
 * TEXMEM_SURFACE_OWNER: among a palettized texture's records, the one whose
 * texinfo the surface was created in. the texture's records in its other
 * palette banks share that surface */
#define TEXMEM_CACHED 1
#define TEXMEM_LOADED 2
#define TEXMEM_UNK_4 4
#define TEXMEM_SURFACE_OWNER 8

typedef struct {
    void *palette;
    Uint16 mode;
    Sint16 bank;
    Sint16 offset;
    Sint16 count;
} NJS_TEXPALETTE;

/* a texture error: the texture's index and global index, Ninja's error code,
 * and GDFS's status and error */
typedef struct {
    Uint32 n;
    Uint32 globalIndex;
    Sint32 texerr; /* an NJD_TEXERR_ code */
    Sint32 gdstat;
    Sint32 gderr;
    Sint32 reserved0;
    Sint32 reserved1;
    Sint32 reserved2;
} NJS_TEXERRSTAT;
#define NJD_TEXERR_OTHER 1
#define NJD_TEXERR_FILEOPEN 2
#define NJD_TEXERR_EXTND 3
#define NJD_TEXERR_HEADER 4
#define NJD_TEXERR_FILELOAD 5
#define NJD_TEXERR_SURFACE 6
#define NJD_TEXERR_MAINMEMORY 7
#define NJD_TEXERR_TEXMEMLOAD 8
#define NJD_TEXERR_GLOBALINDEX 9

/* one frame of a sprite's texture animation: a region of texture texid */
typedef struct {
    Sint16 sx, sy; /* the frame's size */
    Sint16 cx, cy; /* its center, which its corners are placed about */
    Sint16 u1, v1;
    Sint16 u2, v2;
    Sint16 texid;
    Sint16 attr;
} NJS_TEXANIM;
typedef struct {
    NJS_POINT3 p;
    Float sx, sy;
    Angle ang;
    NJS_TEXLIST *tlist;
    NJS_TEXANIM *tanim;
} NJS_SPRITE;

/* attr bits of njDrawSprite2D and njDrawSprite3D */
#define NJD_SPRITE_ANGLE 0x01
#define NJD_SPRITE_COLOR 0x02
#define NJD_SPRITE_HFLIP 0x04
#define NJD_SPRITE_VFLIP 0x08
#define NJD_SPRITE_SCALE 0x10
#define NJD_SPRITE_ALPHA 0x20

typedef struct {
    NJS_POINT2 *p;
    NJS_COLOR *col;
    NJS_COLOR *tex;
    Uint32 num;
} NJS_POINT2COL;
typedef struct {
    NJS_POINT3 *p;
    NJS_COLOR *col;
    NJS_COLOR *tex;
    Uint32 num;
} NJS_POINT3COL;

/* a screen vertex of a polygon, for njDrawPolygon */
typedef struct {
    Float x, y, z;
    Uint32 col;
} NJS_POLYGON_VTX;

/* a screen vertex of a textured polygon, for njDrawTexture and
 * njDrawTextureMemList */
typedef struct {
    Float x, y, z;
    Float u, v;
    Uint32 col;
} NJS_TEXTURE_VTX;

#define NJD_PI 3.141592

/* a line or a plane: a point on it, and its direction or its normal */
typedef struct {
    Float px, py, pz;
    Float vx, vy, vz;
} NJS_LINE, NJS_PLANE;

typedef struct {
    NJS_POINT3 c;
    Float r;
} NJS_SPHERE;

/* an interpolation's parameters. njBezierSpline takes its control point count
 * from iparam[0] */
typedef struct {
    int keys;
    int *iparam;
    float *fparam;
} NJS_SPLINE;

/* the screen: the distance to it, its size and its center, in pixels */
typedef struct {
    Float dist;
    Float w, h;
    Float cx, cy;
} NJS_SCREEN;

/* a view: its matrix, then its position, direction and roll. apx to aroll are
 * its absolute position, direction and roll */
typedef struct {
    NJS_MATRIX m;
    Float px, py, pz;
    Float vx, vy, vz;
    Angle roll;
    Float apx, apy, apz;
    Float avx, avy, avz;
    Angle aroll;
} NJS_VIEW;

typedef struct {
    Float ratten, ipd;
    Float nrr, frr, cosi, cose, idev, odev;
    Float rate, intns;
    /* the specular power, as a step: 0 for the power 0, 1 to 16 for the powers
     * 0.5, 1, 1.5, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96 and 128, and any
     * other step for 128 */
    Int exp;
    Int reserve;
    NJS_POINT3 lpnt;
    NJS_VECTOR lvctr;
    NJS_VECTOR lmvctr;
    NJS_ARGB atten, amb, dif, spc;
    NJS_ARGB mamb, mdif, mspc;
} NJS_LIGHT_CAL;
typedef struct {
    Int lsrc; /* its type bits, as njCreateLight is given them */
    Float iamb, idif, ispc;
    Float nrang, frang;
    void *func;
    Angle iang, oang;
    NJS_ARGB argb;
} NJS_LIGHT_ATTR;
typedef struct {
    NJS_MATRIX mtrx;
    NJS_POINT3 pnt;
    NJS_VECTOR vctr;
    Int stat;
    Int reserve;
    NJS_LIGHT_CAL ltcal; /* what the lighting reads, derived from attr */
    NJS_LIGHT_ATTR attr; /* the light's settings */
} NJS_LIGHT;

typedef struct {
    NJS_ARGB ambient;
    NJS_ARGB diffuse;
    NJS_ARGB specular;
    Float exponent;
} NJS_LIGHT_MATERIAL;
#define NJD_LIGHT_MAX 32
struct nj_light_control {
    NJS_LIGHT *light[NJD_LIGHT_MAX];
    Int count;
};
struct nj_light_queue {
    Int light[NJD_LIGHT_MAX];
    Int count;
};

typedef struct {
    Float px, py, pz;
    Float vx, vy, vz; /* the view direction */
    Angle roll;
    Angle ang; /* the angle of view */
    Float n_clip;
    Float f_clip;
    NJS_VECTOR lx, ly;
} NJS_CAMERA;
typedef struct {
    NJS_CAMERA *camera;
    NJS_MOTION *motion;
} NJS_CACTION;

typedef struct NJS_VERTEX_BUF NJS_VERTEX_BUF;

/* a motion as it is evaluated, node by node */
struct nj_motion_info {
    void *mdata; /* the record of the node the walk reaches next */
    void **p; /* the current node's keys, one pointer for each factor */
    Uint32 *nb; /* its key counts, one for each factor */
    Float frame; /* the frame being evaluated */
    Uint32 nbFrame; /* the motion's length in frames */
    Uint32 factor; /* the index in p and nb of the next factor to take */
    /* null, or a matrix njCnkMotionTransform multiplies the current one by
     * after the node's steps */
    NJS_MATRIX *m;
};
struct nj_motlink_data_info {
    void *mdata;
    void **p;
    Uint32 *nb;
    Float frame;
    Uint32 nbFrame;
    Uint32 factor;
    Uint32 unk_18;
};
/* the size of _nj_context_, the vertex contexts njSetCurrentContext selects
 * from */
#define NJD_CONTEXT_MAX 6

#endif
