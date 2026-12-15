#include "stages/grind_square/scroll.h"

/* De La reads these UV animations from the stage archive */
#ifndef JGR_JP
#define TRACK(id, texture, count)                                              \
    static UvTrack track_##id = {texture, steps_##id, count, 0};               \
    UvAnimation stage6_scroll_##id = {&track_##id, 1}

static UvStep steps_0[8] = {
#include "content/stage6_steps_0.inc"
};
TRACK(0, 0, 8);

static UvStep steps_1[8] = {
#include "content/stage6_steps_1.inc"
};
TRACK(1, 0, 8);

static UvStep steps_2[8] = {
#include "content/stage6_steps_2.inc"
};
TRACK(2, 0, 8);

static UvStep steps_3[8] = {
#include "content/stage6_steps_3.inc"
};
TRACK(3, 0, 8);

static UvStep steps_4[8] = {
#include "content/stage6_steps_4.inc"
};
TRACK(4, 0, 8);

static UvStep steps_5[8] = {
#include "content/stage6_steps_5.inc"
};
TRACK(5, 0, 8);

static UvStep steps_6[8] = {
#include "content/stage6_steps_6.inc"
};
TRACK(6, 0, 8);

static UvStep steps_7[8] = {
#include "content/stage6_steps_7.inc"
};
TRACK(7, 0, 8);

static UvStep steps_8[8] = {
#include "content/stage6_steps_8.inc"
};
TRACK(8, 0, 8);

static UvStep steps_9[8] = {
#include "content/stage6_steps_9.inc"
};
TRACK(9, 0, 8);

static UvStep steps_12[510] = {
#include "content/stage6_steps_12.inc"
};
TRACK(12, 2, 172);

static UvStep steps_17[512] = {
#include "content/stage6_steps_17.inc"
};
TRACK(17, 0, 512);

static UvStep steps_19[512] = {
#include "content/stage6_steps_19.inc"
};
TRACK(19, 1, 512);

static UvStep steps_32[512] = {
#include "content/stage6_steps_32.inc"
};
TRACK(32, 1, 512);

static UvStep steps_13[8] = {
#include "content/stage6_steps_13.inc"
};
TRACK(13, 0, 8);

static UvStep steps_25[8] = {
#include "content/stage6_steps_25.inc"
};
TRACK(25, 0, 8);

static UvStep steps_34[8] = {
#include "content/stage6_steps_34.inc"
};
TRACK(34, 0, 8);
#endif
