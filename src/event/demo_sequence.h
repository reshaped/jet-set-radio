#ifndef JGR_DEMO_SEQUENCE_H
#define JGR_DEMO_SEQUENCE_H

#include "task/demo.h"
#include "demos/textures.h"
#include "task/task.h"
#include "motion/motion.h"

/* nothing sets DEMO_WAIT_TRANSITION or DEMO_SAVE_PROMPT, so a sequence
 * never waits on a transition or shows its save prompt */
enum DemoSequenceState {
    DEMO_COVER = 0,
    DEMO_BIND = 7,
    DEMO_WAIT_TRANSITION = 8,
    DEMO_CHECK_TRACK = 9,
    DEMO_LOAD_TRACK = 10,
    DEMO_WAIT_TRACK = 11,
    DEMO_START_TRACK = 12,
    DEMO_START_PLAYER = 13,
    DEMO_PLAY_GROUP = 14,
    DEMO_WAIT_FADE = 15,
    DEMO_SAVE_PROMPT = 16,
    DEMO_FINISH = 17
};

/* nothing sets DEMO_PLAYER_STOP */
enum DemoPlayerState {
    DEMO_PLAYER_NEW = 0,
    DEMO_PLAYER_IDLE = 1,
    DEMO_PLAYER_PLAY = 2,
    DEMO_PLAYER_DONE = 3,
    DEMO_PLAYER_STOP = 4
};

enum { DEMO_CAMERA_LOOP = 1 };

typedef KeyMotion DemoMotion;

/* the first of EASY, LIT, SHADOW and SIMPLE among an item's flags picks
 * how it draws. with none, it draws nothing. a CAPTURE bit draws it
 * with get_demo_textures's list in place of its own, if it has one */
enum {
    DEMO_ITEM_EASY = 1,
    DEMO_ITEM_LIT = 2,
    DEMO_ITEM_SHADOW = 8,
    DEMO_ITEM_LOOP = 0x10,
    DEMO_ITEM_SIMPLE = 0x20,
    DEMO_ITEM_CAPTURE_A = 0x40,
    DEMO_ITEM_CAPTURE_B = 0x80,
    DEMO_ITEM_CAPTURE_C = 0x100,
    DEMO_ITEM_CAPTURE_MASK =
        DEMO_ITEM_CAPTURE_A | DEMO_ITEM_CAPTURE_B | DEMO_ITEM_CAPTURE_C
};

typedef struct {
    Camera *camera;
    /* null sets camera as it stands. past its end, a motion holds there.
     * with DEMO_CAMERA_LOOP it wraps modulo its frame count, which must be
     * positive */
    DemoMotion *motion;
    unsigned flags;
} DemoCamera;

typedef struct {
    Model *object;
    /* null draws the object still. past its end, a motion holds there.
     * with DEMO_ITEM_LOOP it wraps modulo its frame count, which must be
     * positive */
    DemoMotion *motion;
    TextureList *textures;
    unsigned flags;
} DemoItem;

typedef struct {
    Vec3 direction;
    float intensity, ambient;
    union {
        struct {
            unsigned char blue, green, red, alpha;
        } channels;
        unsigned argb;
    } color;
    unsigned secondary;
} DemoLight;

/* a group's lights, or either light in it, may be null. the light calls
 * then set nothing, and whatever light was set before stays */
typedef struct {
    DemoLight *primary, *secondary;
} DemoLights;

typedef struct {
    DemoCamera *camera;
    DemoLights *lights;
    DemoItem **items; /* one or more items, then a null */
} DemoGroup;

typedef struct DemoCommand DemoCommand;
typedef struct {
    /* null, or the address of a pointer to commands ending at CUE_END */
    DemoCommand **timeline;
    /* one or more groups, then a null. update_demo_sequence never returns
     * when groups is null */
    DemoGroup **groups;
    TextureBinding *textures;
} DemoData;

typedef struct {
    Task task;
    int state, id, group;
    /* 30 Hz frames since the group began, the clock timeline cues read */
    float timer;
    /* selected is the save prompt's answer, nonzero for the save scene.
     * loading is set while the next group's track loads. ending is set once
     * the sequence has asked for the last group's fade-out. mask holds the
     * TEXTURE_ bits of the captures prepare_demo_captures prepared */
    int selected, loading, ending, mask;
    DemoData *data;
} DemoSequence;

/* draw_demo_sequence and ending_save_prompt draw the save prompt alike.
 * save_text's question sits at the top, with its yes and no in a row below.
 * the question and the answer selected are white, and the other gray. a
 * sideways stick moves the answer when its length grows by more than
 * PROMPT_STICK_PUSH in a tick */
#define PROMPT_LEFT 224
#define PROMPT_NO_X 344
#define PROMPT_QUESTION_Y 228
#define PROMPT_ANSWER_Y 264
#define PROMPT_DEPTH -0.05F
#define PROMPT_WHITE 0xffffffff
#define PROMPT_GRAY 0xff808080
#define PROMPT_STICK_PUSH 0.5F

/* the demo sequence plays the demo at demo_buffer, whose ID queued_demo
 * gives as it starts. demo_buffer must hold the demo until the sequence
 * ends. its end sets ended_demo to the ID, and queued_demo to -1 */
void init_demo_sequence(DemoSequence *demo);
void update_demo_sequence(DemoSequence *demo);
void draw_demo_sequence(DemoSequence *demo);
void destroy_demo_sequence(DemoSequence *demo);
/* start a transition that loads demo id into demo_buffer, and set
 * queued_demo to id, which the sequence reads. the sequence must not
 * start until the transition ends */
void play_next_demo(int id);
/* run each of group's commands whose frame is above timer - MOTION_STEP
 * and at most timer. a caller that steps timer by MOTION_STEP runs each
 * once. a null timeline runs nothing. in the original, the call never
 * returns for a command of unknown type */
void update_timeline(DemoCommand **timeline, int group, float timer);
/* prepare the captures any of the demo's items draws from, and keep their
 * TEXTURE_ bits in demo->mask. DEMO_FINISH releases them */
void prepare_demo_captures(DemoSequence *demo);
/* bind demo_textures[id] into demo->data->textures. each list there takes
 * the count and textures of the source list at its index. binding stops at
 * the first null list in either table. a null demo->data->textures binds
 * nothing */
void bind_demo_textures(DemoSequence *demo, int id);
/* the track group of demo id starts with, or -1 for none. for -1 the
 * sequence loads no track, and the stream plays on. neither index is
 * checked */
int demo_track(int id, int group);
/* load_demo_track loads track and holds it at its start. demo_track_ready
 * returns nonzero once the held track can start, and start_demo_track lets
 * it play. load_demo_track(-1) stops the stream */
void load_demo_track(int track);
int demo_track_ready(void);
void start_demo_track(void);
/* the demo player draws one group at a time, in a task under the demo
 * sequence */
void create_demo_player(void);
void set_demo_groups(DemoGroup **groups);
/* start group from frame 0. the demo player counts 30 Hz frames from there */
void set_demo_group(int group);
/* a group is done once its camera and every item have reached the end of
 * their motions. demo_group_ending returns nonzero if the demo player's
 * group will be done frames from now. demo_frames_left returns the whole
 * frames until it is. both return 0 without the demo player */
int demo_group_ending(int frames);
int demo_frames_left(void);
int demo_player_state(void);
int find_free_demo_task_id(void);
int demo_camera_done(float frame, DemoCamera *camera);
int demo_items_done(float frame, DemoItem **items);
void draw_demo_group(DemoGroup *group, float frame);
void draw_demo_items(DemoItem **items, DemoLights *lights, float frame);
void draw_demo_camera(DemoCamera *camera, float frame);
void draw_demo_item(DemoItem *item, DemoLights *lights, float frame);
int demo_item_done(float frame, DemoItem *item);
int demo_easy_light(DemoLights *lights);
int demo_simple_light(DemoLights *lights);
int demo_secondary_light(DemoLights *lights);
int demo_light_vector(DemoLights *lights);
/* the capture item->flags selects, A's over B's and B's over C's, or null
 * while that capture is released. it never returns when no
 * DEMO_ITEM_CAPTURE_MASK bit is set */
TextureList *get_demo_textures(DemoItem *item);

#endif
