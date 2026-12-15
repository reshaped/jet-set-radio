#include "sound/music.h"
#include "timing.h"
#include "camera/camera_parent.h"
#include "task/factories.h"
#include "task/queue.h"
#include "task/transition.h"
#include "game.h"

/* skip an event while events are off. an event that hides the display still
 * ends busy and fades in from black */
static inline void skip_disabled_event(EventInfo *info)
{
    if (info->flags & EVENT_HIDE_DISPLAY) {
        request_end_busy = 1;
        fade_screen(EVENT_FADE_COLOR, -(SCREEN_FADE_STEP * MOTION_STEP));
    }
}

/* give a live parent the event to start. if the parent already holds that
 * event, only a preload's hold is cleared. otherwise the parent releases the
 * texture group and restarts at CAM_EVENT_LOAD_SCRIPT, whatever its state */
static inline void prepare_camera_event(CameraParent *parent, int id)
{
    if (parent->event_id == id) {
        parent->start_flags &= ~CAM_START_PRELOAD;
    } else {
#ifdef NONMATCHING
        release_camera_event_ownership(parent);
#endif
        release_list_textures(EVENT_TEXTURE_GROUP);
        parent->event_id = id;
        parent->state = CAM_EVENT_LOAD_SCRIPT;
        parent->start_flags &= ~CAM_START_PRELOAD;
    }
}

CameraParent *start_camera_event(int id)
{
    EventInfo info;
    CameraParent *parent;

    /* an ID of -1 starts the stage's music, and no event */
    if (id == -1) {
        start_stage_music();
        stage_music_hook();
    }
    if (id < 0 || id > EVENT_COUNT - 1) {
        return 0;
    }
#ifdef NONMATCHING
    if (!lookup_event(id, &info)) {
        return 0;
    }
#else
    lookup_event(id, &info);
#endif
    if (!events_enabled()) {
        skip_disabled_event(&info);
        return 0;
    }
    parent = (CameraParent *)find_task(TASK_CAMERA_PARENT);
    if (parent) {
        prepare_camera_event(parent, id);
        return parent;
    }
    parent = (CameraParent *)create_camera_parent(find_task(TASK_PLAY));
    if (!parent) {
        return 0;
    }
    parent->event_id = id;
    parent->state = CAM_EVENT_LOAD_SCRIPT;
    parent->start_flags &= ~CAM_START_PRELOAD;
    /* CAM_EVENT_SETUP turns the display back on, once the scripts have
     * loaded */
    if (info.flags & EVENT_HIDE_DISPLAY) {
        display_enabled = 0;
    }
    return parent;
}

/* only a parent this call creates becomes forced. an existing one keeps
 * CAM_START_FORCED as it was */
CameraParent *start_forced_camera_event(int id)
{
    EventInfo info;
    CameraParent *parent;

    if (id == -1) {
        start_stage_music();
        stage_music_hook();
    }
    if (id < 0 || id > EVENT_COUNT - 1) {
        return 0;
    }
    if (!events_enabled()) {
#ifdef NONMATCHING
        if (lookup_event(id, &info)) {
            skip_disabled_event(&info);
        }
#else
        lookup_event(id, &info);
        skip_disabled_event(&info);
#endif
        return 0;
    }
    parent = (CameraParent *)find_task(TASK_CAMERA_PARENT);
    if (parent) {
        prepare_camera_event(parent, id);
        return parent;
    }
    parent = (CameraParent *)create_camera_parent(find_task(TASK_PLAY));
    if (!parent) {
        return 0;
    }
    parent->event_id = id;
    parent->state = CAM_EVENT_LOAD_SCRIPT;
    parent->start_flags &= ~CAM_START_PRELOAD;
    parent->start_flags |= CAM_START_FORCED;
    return parent;
}

/* a live parent that is not a preload is returned unchanged, whatever its
 * event ID */
CameraParent *preload_camera_event(int id)
{
    CameraParent *parent;

    if (id < 0 || id > EVENT_COUNT - 1) {
        return 0;
    }
    if (!events_enabled()) {
        return 0;
    }
    parent = (CameraParent *)find_task(TASK_CAMERA_PARENT);
    if (parent) {
        if (!(parent->start_flags & CAM_START_PRELOAD)) {
            return parent;
        }
        if (parent->event_id != id) {
            release_list_textures(EVENT_TEXTURE_GROUP);
            parent->event_id = id;
            parent->state = CAM_EVENT_LOAD_SCRIPT;
            parent->start_flags |= CAM_START_PRELOAD;
        }
        return parent;
    }
    parent = (CameraParent *)create_camera_parent(find_task(TASK_PLAY));
    if (!parent) {
        return 0;
    }
    parent->event_id = id;
    parent->state = CAM_EVENT_LOAD_SCRIPT;
    parent->start_flags |= CAM_START_PRELOAD;
    return parent;
}
