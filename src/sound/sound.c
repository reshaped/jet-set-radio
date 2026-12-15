#include "sound/stream.h"
#include "task/factories.h"

void init_sound(Task *task);
void update_sound(Task *task);
void draw_sound(Task *task);
void destroy_sound(Task *task);

Task *create_sound(Task *parent, void *arg)
{
    SoundTask *sound;
    SoundDriver *driver;
    sound = (SoundTask *)create_task(
        parent, update_sound, draw_sound, init_sound, destroy_sound,
        sizeof(SoundTask), SOUND_TASK,
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
    driver = (SoundDriver *)create_sound_driver(&sound->task, arg);
    sound->driver = &driver->task;
    sound->music_id = driver->music_id;
    sound->music_group = driver->music_group;
    return &sound->task;
}

#define SOUND(task) ((SoundTask *)(task))

void update_sound(Task *task)
{
    update_sound_state(SOUND(task));
    ++SOUND(task)->age;
    /* nothing sets state to -1, 2 or 3, and their cases do nothing */
    switch (SOUND(task)->state) {
    case -1:
    case SOUND_IDLE:
        break;
    case SOUND_TIMING:
        ++SOUND(task)->timer;
        break;
    case 2:
    case 3:
        break;
    }
}

void draw_sound(Task *task)
{
}

#pragma opt_common_subs off
void init_sound(Task *task)
{
    SOUND(task)->state = SOUND_IDLE;
    set_sound_preset(SOUND_PRESET_CENTER);
    set_sound_mode(SOUND_CONSOLE);
    SOUND(task)->previous_music_id = MUSIC_STOP;
    SOUND(task)->previous_music_group = MUSIC_GROUP_OFF;
    SOUND(task)->music_id = MUSIC_STOP;
    SOUND(task)->music_group = MUSIC_GROUP_OFF;
    SOUND(task)->disabled = -1;
}

void destroy_sound(Task *task)
{
}
