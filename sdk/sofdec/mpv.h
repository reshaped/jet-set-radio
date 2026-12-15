/* MPV, Sofdec's MPEG video decoder */
#ifndef SOFDEC_MPV_H
#define SOFDEC_MPV_H

typedef void (*MpvReferenceKernel)(unsigned char *, const unsigned char *,
                                   long);

typedef struct mpv_mc_state {
    MpvReferenceKernel kernel[4];
    unsigned char unobserved_10[4];
    unsigned char *write;
    unsigned char *block;
    long write_pitch;
    long read_pitch;
    unsigned char *first;
    unsigned char *second;
    unsigned char unobserved_2c[8];
} MpvMcState;

typedef struct mpv_picture {
    long width;
    long height;
    long mb_width;
    long mb_height;
    long frame_rate;
    long temporal_ref;
    long coding_type;
    long drop_frame;
    long hours;
    long minutes;
    long seconds;
    long pictures;
} MpvPicture;

typedef struct mpv_err_info {
    void (*callback)(void *arg, long code);
    void *callback_arg;
    long code;
    long delimiter_misses;
    long other_errors;
} MpvErrInfo;

typedef struct mpv_frame {
    unsigned char *chroma_a;
    unsigned char *chroma_b;
    unsigned char *luma;
    short chroma_pitch;
    short luma_pitch;
} MpvFrame;

typedef struct mpv_request {
    MpvFrame first;
    MpvFrame second;
    unsigned char *output;
    MpvPicture *picture;
    long delimiter_misses;
    long other_errors;
} MpvRequest;

typedef struct mpv_input_span {
    unsigned char *data;
    long size;
} MpvInputSpan;

/* MPV's decoder, laid out as far as its request field. decode_state and
 * reserved_1dc hold fields this header doesn't name */
typedef struct mpv_decoder {
    unsigned char decode_state[0x198];
    MpvPicture picture;
    MpvErrInfo err;
    unsigned char reserved_1dc[12];
    MpvRequest request;
} MpvDecoder;
typedef MpvDecoder *MpvHandle;

unsigned char *MPV_SearchDelim(unsigned char *p, int len, int mask);
long MPVLIB_CheckHn(MpvHandle decoder);
long MPVERR_SetCode(MpvHandle decoder, long code);

#endif
