/* a voice plays from voice_bank and a sound from effect_bank, each on a
 * task of its own. an effect is a BANK_SYSTEM cue, which plays at once and
 * needs no task. nothing plays during attract playback */
#include "player/contact_tags.h"
#include "event/attract.h"
#include "player/player_sound.h"

void play_player_effect(Player *player, int sound);
void play_player_effect_9(Player *player, int sound);
PlayerSound *create_grind_loop(Player *player, int sound);
PlayerSound *create_spray_loop(Player *player, int sound);
void queue_stage_shot(Player *player, int sound);

void play_damage_voice(Player *player)
{
    if (player_random(player, 2)) {
        queue_player_voice(player, 3);
    } else {
        queue_player_voice(player, 4);
    }
}

void play_player_voice_0_or_1(Player *player)
{
    if (player_random(player, 2)) {
        queue_player_voice(player, 0);
    } else {
        queue_player_voice(player, 1);
    }
}

void play_player_voice_7_to_9(Player *player)
{
    switch (player_random(player, 3)) {
    case 0:
        queue_player_voice(player, 7);
        break;
    case 1:
        queue_player_voice(player, 8);
        break;
    default:
        queue_player_voice(player, 9);
        break;
    }
}

void player_voice_0(Player *player)
{
    queue_player_voice(player, 0);
}
void player_voice_10(Player *player)
{
    queue_player_voice(player, 10);
}
void player_voice_12(Player *player)
{
    queue_player_voice(player, 12);
}
void player_voice_15(Player *player)
{
    queue_player_voice(player, 15);
}
void player_effect_11(Player *player)
{
    play_player_effect(player, 11);
}
void player_effect_13(Player *player)
{
    play_player_effect_9(player, 13);
}
void play_player_spray_pickup(Player *player)
{
    queue_player_sound(player, 11);
}
void play_player_health_pickup(Player *player)
{
    queue_player_sound(player, 11);
}
void player_effect_15(Player *player)
{
    play_player_effect(player, 15);
}

void play_player_contact(Player *player)
{
    if (has_contact_tag(player->primary_tag, contact_effect_8_tags)) {
        queue_player_sound(player, 8);
    } else {
        queue_player_sound(player, 6);
    }
}

void player_sound_9(Player *player)
{
    queue_player_sound(player, 9);
}
void player_sound_18(Player *player)
{
    queue_player_sound(player, 18);
}
void player_sound_7(Player *player)
{
    queue_player_sound(player, 7);
}

void play_player_hit_3(Player *player)
{
    if (has_contact_tag(player->secondary_tag, hit_tag_18)) {
        queue_player_sound(player, 5);
    } else {
        queue_player_sound(player, 3);
    }
}

void play_player_hit_4(Player *player)
{
    if (has_contact_tag(player->secondary_tag, hit_tag_18)) {
        queue_player_sound(player, 5);
    } else {
        queue_player_sound(player, 4);
    }
}

void player_effect_10(Player *player)
{
    play_player_effect(player, 10);
}
void player_effect_12(Player *player)
{
    play_player_effect_9(player, 12);
}

void play_indexed_player_effect(Player *player, int index)
{
#ifdef NONMATCHING
    if (index < 0 || index >= 8) {
        return;
    }
#endif
    play_player_effect(player, player_effect_sounds[index]);
}

void player_hit_sound_3(Player *player)
{
    queue_player_sound(player, 3);
}

void play_player_surface(Player *player)
{
    int sound;

    if (player->boost_timer) {
        queue_player_sound(player, 17);
    } else if (player->in_water) {
        queue_player_sound(player, 15);
    } else {
        /* primary_tag must be an index of player_surface_sounds. only the
         * port checks that it is */
#ifdef NONMATCHING
        if (player->primary_tag < 0 || player->primary_tag >= 64) {
            return;
        }
#endif
        sound = player_surface_sounds[player->primary_tag];
        if (sound >= 0) {
            queue_player_sound(player, sound);
        }
    }
}

void player_sound_12(Player *player)
{
    queue_player_sound(player, 12);
}
void player_hit_sound_4(Player *player)
{
    queue_player_sound(player, 4);
}

PlayerSound *start_grind_loop(Player *player)
{
    PlayerSound *loop;

    if (has_contact_tag(player->primary_tag, hit_tags_3_15)) {
        loop = create_grind_loop(player, 1);
    } else {
        loop = create_grind_loop(player, 2);
    }
    if (loop && !loop->effect) {
        return 0;
    }
    return loop;
}

PlayerSound *start_spray_loop(Player *player)
{
    PlayerSound *loop = create_spray_loop(player, SKATER_SPRAY_LOOP);

    if (loop && !loop->effect) {
        return 0;
    }
    return loop;
}

void player_sound_40(Player *player)
{
    queue_stage_shot(player, 40);
}

/* each sound's task takes a free ID in this range. with none free, the
 * sound doesn't play */
enum { TASK_PLAYER_SOUND_FIRST = 442, TASK_PLAYER_SOUND_LAST = 472 };

/* with BANK_RIVAL as effect_bank, queue_player_sound drops every sound
 * numbered above LAST_RIVAL_SOUND */
enum { LAST_RIVAL_SOUND = 8 };

#pragma opt_common_subs off
void queue_player_sound(Player *player, int sound)
{
    int id;

    if (attract_playback) {
        return;
    }
    id = find_free_task_id(TASK_PLAYER_SOUND_FIRST, TASK_PLAYER_SOUND_LAST);
    if (id >= 0) {
        if (player->effect_bank == BANK_RIVAL && sound > LAST_RIVAL_SOUND) {
            return;
        }
        create_task_with_arg(&player->task, (TaskCallback)update_player_sound,
                             0, (TaskInit)init_player_sound, 0,
                             sizeof(PlayerSound), id,
                             (void *)((player->effect_bank << 16) | sound), 0);
    }
}

#pragma opt_common_subs reset
void play_player_effect(Player *player, int sound)
{
    if (!attract_playback) {
        play_effect(EFFECT_POSITIONAL, &player->task, 0, BANK_SYSTEM, sound,
                    -1);
    }
}

/* play sound as play_player_effect does. for BANK_SYSTEM, play_effect returns
 * before the switch that tells EFFECT_ALWAYS from EFFECT_POSITIONAL */
void play_player_effect_9(Player *player, int sound)
{
    if (!attract_playback) {
        play_effect(EFFECT_ALWAYS, &player->task, 0, BANK_SYSTEM, sound, -1);
    }
}

void queue_player_voice(Player *player, int sound)
{
    int id;

    if (attract_playback) {
        return;
    }
    id = find_free_task_id(TASK_PLAYER_SOUND_FIRST, TASK_PLAYER_SOUND_LAST);
    if (id >= 0) {
        create_task_with_arg(&player->task, (TaskCallback)update_player_voice,
                             0, (TaskInit)init_player_voice, 0,
                             sizeof(PlayerSound), id,
                             (void *)((player->voice_bank << 16) | sound), 0);
    }
}

PlayerSound *create_grind_loop(Player *player, int sound)
{
    int id;

    if (attract_playback) {
        return 0;
    }
    id = find_free_task_id(TASK_PLAYER_SOUND_FIRST, TASK_PLAYER_SOUND_LAST);
    if (id >= 0) {
        return (PlayerSound *)create_task_with_arg(
            &player->task, (TaskCallback)update_grind_loop, 0,
            (TaskInit)init_grind_loop, 0, sizeof(PlayerSound), id,
            (void *)((player->effect_bank << 16) | sound), 0);
    }
    return 0;
}

PlayerSound *create_spray_loop(Player *player, int sound)
{
    int id;

    if (attract_playback) {
        return 0;
    }
    id = find_free_task_id(TASK_PLAYER_SOUND_FIRST, TASK_PLAYER_SOUND_LAST);
    if (id >= 0) {
        return (PlayerSound *)create_task_with_arg(
            &player->task, (TaskCallback)update_spray_loop, 0,
            (TaskInit)init_spray_loop, 0, sizeof(PlayerSound), id,
            (void *)((player->effect_bank << 16) | sound), 0);
    }
    return 0;
}

/* queue sound on a task that plays it from BANK_STAGE_SHOT, whatever the
 * skater's banks */
void queue_stage_shot(Player *player, int sound)
{
    int id;

    if (attract_playback) {
        return;
    }
    id = find_free_task_id(TASK_PLAYER_SOUND_FIRST, TASK_PLAYER_SOUND_LAST);
    if (id >= 0) {
        create_task_with_arg(&player->task, (TaskCallback)update_stage_shot, 0,
                             (TaskInit)init_stage_shot, 0, sizeof(PlayerSound),
                             id, (void *)sound, 0);
    }
}
