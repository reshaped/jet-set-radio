#include "timing.h"
#include "camera/camera_parent.h"
#include "event/letterbox.h"

Task *script_bars;

void create_script_bars(void)
{
    script_bars = ensure_letterbox(find_task(camera_parent_id()));
    set_letterbox_depth(LETTERBOX_TOP, -0.3F);
    set_letterbox_depth(LETTERBOX_BOTTOM, -0.3F);
}

/* take the bars off the screen. the US release deletes them. JP and EU hide
 * them within a tick, and keep them */
void clear_script_bars(void)
{
#if defined(JGR_EU) || defined(JGR_JP)
    hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
#else
    delete_task(script_bars);
#endif
}

void show_bars_in_half_second(void)
{
    show_letterbox(0.5F);
}

void show_bars_at_once(void)
{
    show_letterbox(1.0F / GAME_TICKS_PER_SECOND);
}

void show_bars_in_frames(float frames)
{
    show_letterbox(frames / 30);
}

void hide_bars_in_half_second(void)
{
    hide_letterbox(0.5F);
}

void hide_bars_at_once(void)
{
    hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
}

void hide_bars_in_frames(float frames)
{
    hide_letterbox(frames / 30);
}
