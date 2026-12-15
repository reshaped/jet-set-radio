#ifndef JGR_CAMERA_PARENT_H
#define JGR_CAMERA_PARENT_H

#include "task/event.h"
#include "event/script.h"
#include "draw/fade.h"
#include "textures/texture.h"

/* CameraParent.state. init_camera_parent sets INIT, whose update would move
 * to SELECT. create_task runs that init at once, and each of the three
 * starters then sets LOAD_SCRIPT before any update. from there an event climbs
 * the values to FINISH. a state that runs a script leaves for DELAY to wait,
 * then comes back. READY's case falls into BEGIN's. nothing sets BEGIN or a
 * fade state */
enum {
    CAM_EVENT_INIT = 0,
    CAM_EVENT_SELECT = 3,
    CAM_EVENT_FADE_IN = 4,
    CAM_EVENT_WAIT_FADE_IN = 5,
    CAM_EVENT_FADE_OUT = 6,
    CAM_EVENT_WAIT_FADE_OUT = 7,
    CAM_EVENT_LOAD_SCRIPT = 8,
    CAM_EVENT_WAIT_SCRIPT = 9,
    CAM_EVENT_SETUP = 10,
    CAM_EVENT_RUN_SETUP = 11,
    CAM_EVENT_WAIT_BANKS = 12,
    CAM_EVENT_LOAD_TEXTURES = 13,
    CAM_EVENT_WAIT_TEXTURES = 14,
    CAM_EVENT_READY = 15,
    CAM_EVENT_BEGIN = 16,
    CAM_EVENT_DELAY = 17,
    CAM_EVENT_PLAY = 18,
    CAM_EVENT_CLEANUP = 19,
    CAM_EVENT_FINISH = 20
};

enum {
    /* the release group of an event's textures, numbered past enum
     * TextureGroup's. the parent releases it when its event ends or changes */
    EVENT_TEXTURE_GROUP = 13,
    /* CameraParent.start_flags. a preload waits at READY until its event is
     * started. a forced event ignores should_cancel_event */
    CAM_START_PRELOAD = 1,
    CAM_START_FORCED = 2,
    /* CameraParent.cleanup_flags. the end of the cleanup script acts on them */
    CAM_CLEANUP_PLAYER_POSE = 1, /* the skater takes the event skater's pose */
    CAM_CLEANUP_PLAYER_VIEW = 2 /* the player view takes the camera's pose */
};

/* the color of an event's fades, opaque black in packed ARGB */
#define EVENT_FADE_COLOR 0xff000000

/* an event's three scripts, in the order they run. only the playback script
 * may stop at SCRIPT_WAIT_UNTIL: the parent loops forever on one in setup or
 * cleanup */
enum { EVENT_SETUP, EVENT_PLAYBACK, EVENT_CLEANUP, EVENT_SCRIPT_COUNT };
typedef struct {
    ScriptCommand *entries[EVENT_SCRIPT_COUNT];
} EventData;

/* event_resources is the head of event_buffer, where the loaded event's data
 * begins with its scripts. while event_enabled is zero, no event starts.
 * event_enabled starts as one, and nothing writes it */
extern EventData *event_resources;
extern signed char event_enabled;

/* the camera parent is the task that runs an event. it loads the event's
 * scripts and textures, then runs the three scripts in order. its waits count
 * 30 Hz frames, MOTION_STEP to a tick */
struct CameraParent {
    Task task;
    int state, resume_state, event_id; /* a delay returns to resume_state */
    /* wait_frame counts a delay's frames from zero up to delay. elapsed
     * counts frames from the start of playback, as SCRIPT_WAIT_UNTIL names
     * them. unused_time is written and never read */
    float wait_frame, elapsed, unused_time;
    unsigned char *buffer; /* where the event's textures load */
    TextureBinding *textures; /* the lists set_script_textures names, or null */
    ScriptCommand *command;
    float delay;
    int cleanup_flags;
    /* skip_timer counts the ticks that end in PLAY or DELAY. the port counts
     * a DELAY tick only where the delay resumes playback */
    unsigned start_flags, skip_timer;
};

int events_enabled(void);
/* point every READ_TEXTURES read in reads at buffer and rebase its image
 * pointers. each pointer moves by buffer minus the read's first image, so
 * that image lands on buffer. reads ends at partition PARTITION_COUNT, and
 * a read's bindings at a null list */
void rebase_event_textures(ArchiveRead *reads, unsigned char *buffer);
/* return TASK_CAMERA_PARENT, whether or not a camera parent exists */
int camera_parent_id(void);
/* set CAM_CLEANUP_ bits on the camera parent, which must exist. the original
 * dereferences a missing one, and the port does nothing */
void set_camera_cleanup_flags(int flags);
/* give the player view the scripted camera's pose through set_player_view.
 * without a scripted camera it does nothing */
void apply_camera_to_player_view(void);
/* each starts a TASK_TRANSITION child of parent for event id, so no
 * TASK_TRANSITION may exist at the call. load_event_script runs the event's
 * transition script. load_event_textures starts the event's texture reads
 * into parent->buffer, with parent->textures as the first read's lists.
 * without parent->textures it starts nothing */
void load_event_script(CameraParent *parent, int id);
void load_event_textures(CameraParent *parent, int id);
/* start the delay cmd asks for, less three ticks. SCRIPT_WAIT asks for
 * a.value frames. any other opcode asks for the frames until elapsed reaches
 * a.value. the parent then resumes its present state at the command after
 * cmd */
void wait_for_script(CameraParent *parent, ScriptCommand *cmd);
/* return nonzero while TASK_RETRY_MENU or TASK_RESULTS exists, or TASK_PLAY
 * doesn't. the parent then deletes itself unless it was started forced */
int should_cancel_event(void);
void update_camera_parent(Task *base);
void draw_camera_parent(Task *base);
void init_camera_parent(Task *base);
/* the task's destroy. it releases EVENT_TEXTURE_GROUP. each active enemy
 * slot whose bank has a retain count of 0 or less then becomes unused. the
 * port first gives back what the parent claimed */
void destroy_camera_parent(Task *base);
#ifdef NONMATCHING
enum { CAM_OWN_BUSY = 1, CAM_OWN_EVENT = 2 };
/* the port records what a parent has taken. CAM_OWN_BUSY marks the busy
 * state, and CAM_OWN_EVENT the current event ID.
 * release_camera_event_ownership ends busy and clears the ID where the record
 * holds them. the original keeps no record. a parent it cancels leaves the
 * busy state and the event ID as they were */
void claim_camera_event_ownership(CameraParent *parent, unsigned mask);
void release_camera_event_ownership(CameraParent *parent);
#endif

#endif
