#include "camera/camera_parent.h"
#include "task/transition.h"
#include "archives/enemy_cache.h"

void draw_camera_parent(Task *task)
{
}

void destroy_camera_parent(Task *task)
{
#ifdef NONMATCHING
    release_camera_event_ownership((CameraParent *)task);
#endif
    release_list_textures(EVENT_TEXTURE_GROUP);
    release_unused_enemy_slots();
}
