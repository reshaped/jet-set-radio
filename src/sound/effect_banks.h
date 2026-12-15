#ifndef JGR_EFFECT_BANKS_H
#define JGR_EFFECT_BANKS_H

#include "sound/playback.h"

/* the sound_loads entries that load an enemy's sounds. play_effect's channel
 * modes take one, and lookup_channel_effect picks the effect's table by it.
 * LOVE, NOIZ and POISON have three channels each, whose entries load one
 * file */
enum EffectChannel {
    CHANNEL_BOMB = 27,
    CHANNEL_BENZ = 28,
    CHANNEL_FIRE = 29,
    CHANNEL_HELICOPTER = 30,
    CHANNEL_KARATE = 31,
    CHANNEL_RIOT_POLICE = 32,
    CHANNEL_FINAL = 33,
    CHANNEL_LOVE_1 = 34,
    CHANNEL_LOVE_2 = 35,
    CHANNEL_LOVE_3 = 36,
    CHANNEL_NOIZ_1 = 37,
    CHANNEL_NOIZ_2 = 38,
    CHANNEL_NOIZ_3 = 39,
    CHANNEL_ONISHIMA = 40,
    CHANNEL_PATROL_CAR = 41,
    CHANNEL_POISON_1 = 42,
    CHANNEL_POISON_2 = 43,
    CHANNEL_POISON_3 = 44,
    CHANNEL_POLICE = 45,
    CHANNEL_POLICE_BIKE = 46,
    CHANNEL_PARACHUTIST = 47,
    CHANNEL_ROCKET = 48,
    CHANNEL_ROKKAKU_1 = 49,
    CHANNEL_ROKKAKU_2 = 50,
    CHANNEL_SNIPER = 51,
    CHANNEL_TANK = 52,
    CHANNEL_TURBAN = 53,
    CHANNEL_DENKI = 54,
    CHANNEL_ZAKO = 55
};

/* the ports a PlaybackInfo's group lets its effect take. PORT_SHOT_n and
 * PORT_MIDI_n name one port, and PORT_STREAM_EFFECT names
 * streams[STREAM_EFFECTS]. a pair's effect takes either of its two ports that
 * is free. while both are taken, the pair's effects take the two in turn. no
 * other group takes MIDI ports 1 and 2 */
enum EffectPortGroup {
    PORT_SHOT_0 = 0,
    PORT_SHOT_1 = 1,
    PORT_SHOT_2 = 2,
    PORT_SHOT_3 = 3,
    PORT_SHOT_4 = 4,
    PORT_SHOT_5 = 5,
    PORT_SHOT_6 = 6,
    PORT_SHOT_7 = 7,
    PORT_SHOT_PAIR_3_4 = 8,
    PORT_MIDI_0 = 9,
    PORT_MIDI_3 = 10,
    PORT_MIDI_4 = 11,
    PORT_MIDI_5 = 12,
    PORT_MIDI_6 = 13,
    PORT_MIDI_7 = 14,
    PORT_MIDI_PAIR_1_2 = 15,
    PORT_MIDI_PAIR_3_4 = 16,
    PORT_MIDI_PAIR_5_6 = 17,
    PORT_STREAM_EFFECT = 18
};

/* effect_bank_n is the PlaybackInfo table of logical bank n, indexed by
 * sound */
extern PlaybackInfo effect_bank_0[];
extern PlaybackInfo effect_bank_1[];
extern PlaybackInfo effect_bank_2[];
extern PlaybackInfo effect_bank_3[];
extern PlaybackInfo effect_bank_4[];
extern PlaybackInfo effect_bank_5[];
extern PlaybackInfo effect_bank_6[];
extern PlaybackInfo effect_bank_7[];

/* the enemy channels' tables, which lookup_channel_effect picks by channel.
 * BANK_ENEMY_1 to BANK_ENEMY_4 have no tables of their own */
extern PlaybackInfo police_sounds[];
extern PlaybackInfo onishima_sounds[];
extern PlaybackInfo patrol_car_sounds[];
extern PlaybackInfo police_bike_sounds[];
extern PlaybackInfo riot_police_sounds[];
extern PlaybackInfo parachutist_sounds[];
extern PlaybackInfo helicopter_sounds[];
extern PlaybackInfo tank_sounds[];
extern PlaybackInfo bomb_sounds[];
extern PlaybackInfo fire_sounds[];
extern PlaybackInfo karate_sounds[];
extern PlaybackInfo rocket_sounds[];
extern PlaybackInfo sniper_sounds[];
extern PlaybackInfo zako_sounds[];
extern PlaybackInfo turban_sounds[];
extern PlaybackInfo denki_sounds[];
extern PlaybackInfo benz_sounds[];
extern PlaybackInfo rokkaku_1_sounds[];
extern PlaybackInfo rokkaku_2_sounds[];
extern PlaybackInfo final_sounds[];

/* the LOVE, NOIZ and POISON channels share these tables. their _1 channels take
 * effect_bank_8, _2 effect_bank_9 and _3 effect_bank_10 */
extern PlaybackInfo effect_bank_8[];
extern PlaybackInfo effect_bank_9[];
extern PlaybackInfo effect_bank_10[];

extern PlaybackInfo effect_bank_15[];
extern PlaybackInfo effect_bank_16[];
extern PlaybackInfo effect_bank_17[];
/* lookup_effect reads effect_bank_18 by the sound's number, then renumbers the
 * sound for its entry in partition PART_E_SND_SE */
extern PlaybackInfo effect_bank_18[];

/* return &base[id]. ((id << 3) - id) * 4 is id * 28, a PlaybackInfo's size
 * in bytes. id must index the table */
static inline PlaybackInfo *bank_sound(PlaybackInfo *base, int id)
{
    return (PlaybackInfo *)((char *)base + ((id << 3) - (unsigned)id) * 4);
}

#endif
