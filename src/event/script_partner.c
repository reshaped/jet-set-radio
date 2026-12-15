#include "vmu/vibration.h"
#include "event/script_partner.h"

ScriptPartner *script_partner;

void script_vibration(int pattern)
{
    start_vibration(pattern, 1.0F);
}

void create_script_partner(void)
{
    Task *parent = find_task(camera_parent_id());
    int id = find_free_script_task_id();
    script_partner = (ScriptPartner *)create_task(
        parent, (TaskCallback)update_script_partner,
        (TaskCallback)draw_script_partner, (TaskCallback)init_script_partner,
        (TaskCallback)destroy_script_partner, sizeof(ScriptPartner), id,
        TASK_WHEN_BUSY);
}

void position_script_partner(float x, float y, float z)
{
    ScriptPartner *partner = script_partner;
    partner->path = 0;
    partner->path_frame = 0.0F;
    partner->frame = 0.0F;
    partner->position.x = x;
    partner->position.y = y;
    partner->position.z = z;
    partner->state = SKATER_LOOP;
    select_partner_motion(partner, SCRIPT_IDLE_CLIP);
}

void set_script_partner_path(KeyMotion *path)
{
    ScriptPartner *partner = script_partner;
    partner->path = path;
    partner->path_frame = 0.0F;
    partner->flags &= ~PARTNER_PING_PONG_PATH;
}

void set_script_partner_ping_pong_path(KeyMotion *path)
{
    ScriptPartner *partner = script_partner;
    partner->path = path;
    partner->path_frame = 0.0F;
    partner->flags |= PARTNER_PING_PONG_PATH;
}
