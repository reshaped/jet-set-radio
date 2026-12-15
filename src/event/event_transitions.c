#include "archives/read_list.h"
#include "task/event.h"
#include "task/transition_private.h"

static TransitionStep scripts[EVENT_COUNT][2] = {
#include "content/event_transition_scripts.inc"
};

/* a list per event, since load_event_textures writes the event's texture
 * bindings into its first read */
static ArchiveRead texture_reads[EVENT_COUNT][2] = {
#include "content/event_transition_textures.inc"
};

#define ROW8(arr, i)                                                           \
    arr[(i) + 0], arr[(i) + 1], arr[(i) + 2], arr[(i) + 3], arr[(i) + 4],      \
        arr[(i) + 5], arr[(i) + 6], arr[(i) + 7]

#define ROWS_112(arr)                                                          \
    ROW8(arr, 0), ROW8(arr, 8), ROW8(arr, 16), ROW8(arr, 24), ROW8(arr, 32),   \
        ROW8(arr, 40), ROW8(arr, 48), ROW8(arr, 56), ROW8(arr, 64),            \
        ROW8(arr, 72), ROW8(arr, 80), ROW8(arr, 88), ROW8(arr, 96),            \
        ROW8(arr, 104)

TransitionStep *event_scripts[EVENT_COUNT] = {ROWS_112(scripts)};
ArchiveRead *event_texture_reads[EVENT_COUNT] = {ROWS_112(texture_reads)};
