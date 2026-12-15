#ifndef JGR_EVENTS_H
#define JGR_EVENTS_H

#include "archives/requests.h"
#include "task/transition.h"

enum { EVENT_COUNT = 112 };
enum EventFlags {
    EVENT_HIDE_DISPLAY = 1,
    EVENT_ALLOW_FADE = 2,
    EVENT_KEEP_LETTERBOX_JP = 8,
    EVENT_CAN_SKIP = 0x20
};

typedef struct CameraParent CameraParent;

/* each event's load script and texture read list, by event ID. the camera
 * parent rewrites a read list's bindings and addresses before it loads */
extern TransitionStep *event_scripts[EVENT_COUNT];
extern ArchiveRead *event_texture_reads[EVENT_COUNT];
/* both return null for an ID outside the catalogue */
TransitionStep *get_event_script(int id);
ArchiveRead *get_event_texture_reads(int id);

/* nonzero while the camera parent exists, which includes a preload */
int event_in_progress(void);
/* play an event on the camera parent, and return the parent. a live parent
 * with another event switches to this one. one with this event only stops
 * being a preload. when the call creates the parent for an
 * EVENT_HIDE_DISPLAY event, it clears display_enabled.
 *
 * it returns null for an ID outside the catalogue, and while events_enabled
 * returns 0. in the second case, an EVENT_HIDE_DISPLAY event first sets
 * request_end_busy and starts a screen fade. for an ID of -1 it starts the
 * stage's music, then returns null */
CameraParent *start_camera_event(int id);
/* start_camera_event, but a parent the call creates gets CAM_START_FORCED.
 * the flag exempts the event from should_cancel_event. a live parent keeps
 * the flag it has, and display_enabled stays as it is */
CameraParent *start_forced_camera_event(int id);
/* load an event without playing it. it returns null for an ID outside the
 * catalogue, and while events_enabled returns 0. a live preload of another
 * event switches to this one. a live parent that isn't a preload is returned
 * unchanged */
CameraParent *preload_camera_event(int id);

typedef struct {
    int id;
    unsigned flags;
    char name[52];
    int stage, area;
} EventInfo;

/* current_event_id is the event whose playback has begun, and EVENT_NONE
 * again once its cleanup script ends. the original leaves it set when the
 * camera parent is deleted in between. previous_event_id is the last event
 * whose cleanup script ended, and nothing reads it */
extern int current_event_id, previous_event_id;
/* the catalogue, which lookup_event indexes by event ID */
extern EventInfo events[EVENT_COUNT];

/* copy the event's entry to dest and return 1. an ID outside the catalogue
 * returns 0 and leaves dest as it was */
int lookup_event(int id, EventInfo *dest);
int current_event(void);
/* the event ID that names no event */
#define EVENT_NONE (-1)
void set_current_event(int id);
void set_previous_event(int id);

#endif
