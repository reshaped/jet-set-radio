#define KAMUI_111
#include <kamui.h>
#include <sg_xpt.h>
#include <njtypes.h>
#include "ninja/njcnkparams.h"

#ifndef NJ_GLOBAL_DP
typedef struct {
    Uint32 keyframe;
    Angle key;
} NJS_MKEY_A1;

typedef void (*vector_sampler)(NJS_MKEY_F *, Uint32, Uint32, Float *);
typedef void (*angle_sampler)(NJS_MKEY_A1 *, Uint32, Uint32, Angle *);
#endif

Uint32 _nj_texture_memory_size = 1024 * 1024; /* in bytes */
Int _nj_flat_model_flag_ = 0;
Uint32 _nj_vertex_buffer_op_ = 0;
Uint32 _nj_vertex_buffer_om_ = 0;
Uint32 _nj_vertex_buffer_tp_ = 0;
Uint32 _nj_vertex_buffer_tm_ = 0;
Uint32 _nj_vertex_buffer_pt_ = 0;
Int _nj_flip_on_ = 1;
void (*_nj_eor_function_)(void) = NULL;
void (*_nj_eor_function2_)(void) = NULL;

Uint32 _nj_cnk_easy_bump_lt_color_ = 0xff000000;
Uint32 _nj_cnk_simple_bump_lt_color_ = 0xff000000;
Float _nj_uv_scroll_u_ = 0.0F;
Float _nj_uv_scroll_v_ = 0.0F;
Int _nj_rotate_func_flag_ = 0;

NJS_TEXLIST *_nj_current_texlist = NULL;
NJS_TEXMEMLIST *_nj_texmemlist = NULL;
Uint32 _nj_texmemsize = 0;
/* the global index of the texture last set. a set of the same index doesn't
 * load its parameters again. -1 stands for none */
Uint32 _nj_current_texture = -1;
Uint32 _nj_current_texture_bank = -1;
/* the global index a loaded texture takes when it brings none of its own.
 * the loaders count it down past the indexes in use, and give the texture the
 * first free one. it starts at 0xffffffef, the highest njInitTextureGlobalIndex
 * allows */
Uint32 _nj_user_globalIndex = -17;
Uint32 _nj_texglobal_color_ = 0;
Int _nj_texload_wait_ = 1;
Int _nj_loadtexreq_mode_ = 2;
Int _nj_loadtexreq_i_ = 0;
Uint32 _nj_vertex_buffer_size_ = 0;
Uint32 *_nj_usr_vertex_buffer_ptr_ = NULL;
Uint32 _nj_usr_vertex_buffer_size_ = 0;

/* pad object to a multiple of CACHE_LINE bytes. an object whose size is
 * already a multiple gets a whole CACHE_LINE more */
#define CACHE_TAIL(object)                                                     \
    static Uint8 object##_pad[CACHE_LINE - sizeof(object) % CACHE_LINE]

NJS_SCREEN _nj_screen_;
NJS_MATRIX *_nj_current_matrix_ptr_;
NJS_MATRIX *_nj_base_matrix_ptr_;
NJS_POINT2 _nj_2d_clip_[2];
Float _nj_near_clip_;
Float _nj_far_clip_;
Float _nj_scr_aspect_x_;
Float _nj_scr_aspect_y_;
Int _nj_display_mode_;
Int _nj_frame_mode_;
Int _nj_waitvsync_count;
Uint32 _nj_control_3d_flag_;

Uint32 _nj_start_vertex_op;
Uint32 _nj_start_vertex_om;
Uint32 _nj_start_vertex_tp;
Uint32 _nj_start_vertex_tm;
Uint32 _nj_start_vertex_pt;
Int _nj_frame_size_w;
Int _nj_frame_size_h;

NJS_VERTEX_BUF *_nj_vertex_buf_;
Int _nj_vertex_num_;
Int _nj_calc_vertex_;
Int _nj_calc_polygon_;
Int _nj_draw_polygon_;
Uint32 _nj_constant_attr_and_;
Uint32 _nj_constant_attr_or_;
NJS_ARGB _nj_constant_material_;
Uint32 _nj_cnk_blend_mode_;
Uint32 _nj_vsync_count_;

Float _nj_depth_near_;
Float _nj_depth_far_;
Float _nj_depth_range_;
Int _nj_vertex_offset_;
Int _nj_depth_enable_;
volatile Int _nj_fatal_err_callback_;
#ifndef NJ_GLOBAL_DP
NJS_CAMERA _nj_motion_camera_;
#endif
Int _nj_max_stack_size_;
Int _nj_stack_size_;

Sint32 _nj_tex_count;
char _nj_current_texture_path[256];
Uint32 _nj_tex_max_free_size;
NJS_TEXERRSTAT _nj_texerr_;
Sint8 *_nj_texture_buffer_st;
Uint32 _nj_texture_buffer_max_size;

volatile Int _nj_eor_flag_;
volatile Int _nj_eov_flag_;
volatile Int _nj_render_flag_;
#ifndef NJ_GLOBAL_DP
volatile Int _nj_palext_height_ratio_;
#endif
NJS_TEXSURFACE _nj_framebuffer_surface0_;
NJS_TEXSURFACE _nj_framebuffer_surface1_;
Uint32 _nj_frame_addr_0_;
Uint32 _nj_frame_addr_1_;

KMVERTEXCONTEXT _nj_context_[NJD_CONTEXT_MAX];
struct tagKMVERTEXCONTEXT *_nj_current_ctx_;
Uint32 _nj_ctx_color_mode_[NJD_CONTEXT_MAX];
Uint32 *_nj_color_mode_;
KMVERTEXBUFFDESC _nj_vertex_buffer_;
KMVERTEXCONTEXT _nj_background_ctx_;
KMSYSTEMCONFIGSTRUCT _nj_SystemConfigStruct_;
PKMSURFACEDESC _nj_ppSurfaceArray[2];
Uint32 _nj_wait_vsync_in_;
Uint32 _nj_wait_vsync_out_;

void (*_nj_motion_data_func_)(NJS_OBJECT *obj);
void (*_nj_shape_data_func_)(NJS_OBJECT *obj);
void (*_nj_motion_translate_)(NJS_OBJECT *obj);
void (*_nj_motion_rotate_)(NJS_OBJECT *obj);
void (*_nj_motion_scale_)(NJS_OBJECT *obj);
void (*_nj_motion_rotate_zxy_)(NJS_OBJECT *obj);
void (*_nj_motion_shape_)(NJS_OBJECT *obj);
struct nj_motion_info _nj_motion_data_info_;
struct nj_motion_info _nj_shape_data_info_;
Uint16 _nj_mot_data_cnt_;
Uint16 _nj_mot_data_type_;
Uint16 _nj_mot_shape_data_cnt_;
Uint16 _nj_mot_shape_data_type_;
#ifndef NJ_GLOBAL_DP
struct nj_motion_info _nj_cmotion_data_info_;
struct nj_motion_info _nj_lmotion_data_info_;
NJS_LIGHT _nj_motion_light;
#endif

void (*_nj_motlink_data_func_[2])(NJS_OBJECT *object);
void (*_nj_shapelink_data_func_[2])(NJS_OBJECT *object);
void (*_nj_int_f_func_)(Float *values, Float *out, Float rate);
void (*_nj_int_a_func_)(Angle *values, Angle *out, Float rate);
void (*_nj_motion_translate_data_[2])(NJS_OBJECT *object);
void (*_nj_motion_rotate_data_[2])(NJS_OBJECT *object);
void (*_nj_motion_scale_data_[2])(NJS_OBJECT *object);
void (*_nj_motion_shape_data_[2])(NJS_OBJECT *object);
struct nj_motlink_data_info _nj_motlink_data_info_[2];
struct nj_motlink_data_info _nj_shapelink_data_info_[2];
Uint16 _nj_motlink_data_cnt_[2];
Uint16 _nj_motlink_data_type_[2];
Uint16 _nj_motlink_shape_data_cnt_[2];
Uint16 _nj_motlink_shape_data_type_[2];

Uint16 _nj_mot_current_data_;
Float _nj_mot_current_frame_;
Uint16 _nj_pos_int_flag_;
Uint16 _nj_ang_int_flag_;
Uint16 _nj_scl_int_flag_;
Uint16 _nj_pnt_int_flag_;
Uint16 _nj_nml_int_flag_;
Float _nj_motion_link_pos_[12];
Float _nj_motion_link_scl_[12];
Angle _nj_motion_link_ang_[12];
Float _nj_motion_link_qua_[2][4];
NJS_POINT3 *_nj_shape_link_point_[4];
NJS_VECTOR *_nj_shape_link_normal_[4];

void (*_nj_motion_int_f_func_)(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                               Float *out);
void (*_nj_motion_int_a_func_)(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                               Angle *out);
void (*_nj_draw_model_sub_)(NJS_MODEL *model);
Uint16 _nj_mot_spline_cnt_;
Uint16 _nj_mot_shape_spline_cnt_;
Float *_nj_shape_buf_;
#ifndef NJ_GLOBAL_DP
vector_sampler _nj_cmotion_int_f_func_;
vector_sampler _nj_cmotion_int_l_func_;
angle_sampler _nj_cmotion_int_a_func_;
vector_sampler _nj_lmotion_int_f_func_;
#endif

Float *_nj_mot_pos_buf_ptr_;
Float *_nj_mot_scl_buf_ptr_;
Angle *_nj_mot_ang_buf_ptr_;
#ifndef NJ_GLOBAL_DP
Float *_nj_cmot_pos_buf_ptr_;
Float *_nj_cmot_vect_buf_ptr_;
Angle *_nj_cmot_roll_buf_ptr_;
Angle *_nj_cmot_ang_buf_ptr_;
Float *_nj_lmot_pos_buf_ptr_;
Float *_nj_lmot_vect_buf_ptr_;
Float *_nj_lmot_rgb_buf_ptr_;
Float *_nj_lmot_inten_buf_ptr_;
Float *_nj_lmot_rang_buf_ptr_;
Angle *_nj_lmot_ang_buf_ptr_;
#endif

NJS_TEXSURFACE _nj_tex_err_surface;
Sint32 _nj_tex_ext_;
Sint32 _nj_palette_bpp_;
Sint32 _nj_palette_mode_;
Uint32 _nj_current_texture_back_;
Uint32 _nj_current_texture_bank_back_;
Int _nj_matrix_flag_;
void (*_nj_motion_callback_)(NJS_OBJECT *obj);

Uint32 *_nj_d3p_sq_ptr_;
Uint32 *_nj_d3t_sq_ptr_;
CnkVertexParams _nj_vertex_easy;
CACHE_TAIL(_nj_vertex_easy);
CnkVertexParams _nj_vertex_simple;
CACHE_TAIL(_nj_vertex_simple);
Int _nj_cnk_easy_vtype_;
Float _nj_cnk_easy_bump_tex_vector_[6];
Float _nj_cnk_simple_bump_tex_vector_[6];

#pragma section 32
/* SHC's #pragma section 32 puts what follows in sections of their own. the
 * link starts them on CACHE_LINE boundaries. in the port, CACHE_ALIGNED puts
 * each object it marks on a CACHE_LINE boundary instead.
 * njInitView and njClearMatrix move matrices by pairs of floats, which need
 * 8-byte-aligned addresses */
#ifdef NONMATCHING
#define CACHE_ALIGNED __attribute__((aligned(CACHE_LINE)))
#else
#define CACHE_ALIGNED
#endif

/* each light color fills a CACHE_LINE of its own. the unread static after it
 * holds the line's other 16 bytes */
NJS_ARGB _nj_lcolor_easy = {1.0F, 1.0F, 1.0F, 1.0F};
static NJS_ARGB easy_light_reserved_color = {0.0F};
NJS_ARGB _nj_lcolor_simple = {1.0F, 1.0F, 1.0F, 1.0F};
static NJS_ARGB simple_light_reserved_color = {0.0F};
CACHE_ALIGNED NJS_MATRIX _nj_unit_matrix_ = {
    1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F,
    0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F,
};

NJS_VIEW *_nj_view_;
CACHE_TAIL(_nj_view_);
CACHE_ALIGNED NJS_MATRIX _nj_view_matrix_;
CACHE_ALIGNED NJS_MATRIX _nj_tmp_local_mtrx_;

#ifdef NONMATCHING
CACHE_ALIGNED CnkLightBuffer _nj_cnk_easy_multilight_buffer_;
CACHE_ALIGNED CnkLightBuffer _nj_cnk_simple_multilight_buffer_;
#else
/* the original spells each CnkLightBuffer field as an object of its own, in
 * the struct's order. njSystem.c writes the light count at the matrix's [16],
 * one past its end, which is easy_light_count or simple_light_count */
Float _nj_cnk_easy_multilight_buffer_[16];
static Int easy_light_count;
static Float easy_light_reserved[3];
Float _nj_cnk_easy_multilight_buffer_mdst_[4];
Float _nj_cnk_easy_multilight_buffer_dst_[48];
Float _nj_cnk_simple_multilight_buffer_[16];
static Int simple_light_count;
static Float simple_light_reserved[3];
Float _nj_cnk_simple_multilight_buffer_mdst_[4];
Float _nj_cnk_simple_multilight_buffer_dst_[48];
#endif

Int _nj_cnk_clip_num_;
Int _nj_cnk_clip_vtx_;
Int _nj_cnk_plist_stack_cnt_;
#define POLYGON_CACHE_SLOTS 125

/* the polygon lists NJD_CB_CP caches, by the index in its chunk's high byte.
 * NJD_CB_DP draws the list at its own index. a model's indexes must be below
 * POLYGON_CACHE_SLOTS, and each must be cached before it is drawn */
Sint16 *_nj_cnk_polygon_cache_tbl_[POLYGON_CACHE_SLOTS];

NJS_LIGHT_MATERIAL _nj_light_material_;
CACHE_TAIL(_nj_light_material_);
struct nj_light_control _nj_light_control_;
CACHE_TAIL(_nj_light_control_);
struct nj_light_queue _nj_light_queue_;
CACHE_TAIL(_nj_light_queue_);

CACHE_ALIGNED NJS_MATRIX _nj_camera_matrix_;
NJS_ARGB _nj_diff0_;
NJS_ARGB _nj_ambi0_;
NJS_ARGB _nj_diff1_;
NJS_ARGB _nj_ambi1_;
