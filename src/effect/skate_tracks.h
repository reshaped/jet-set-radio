#ifndef JGR_SKATE_TRACKS_H
#define JGR_SKATE_TRACKS_H

#include "effect/effect_motion.h"
#include "motion/mesh.h"

/* a track stops at TRACK_MAX_SAMPLES samples of two vertices each, short of
 * the TRACK_VERTICES its arrays hold */
enum { TRACK_MAX_SAMPLES = 17, TRACK_VERTICES = 40 };

/* the tracks of a skater's skates. corners[i] is skate i's quad, the
 * Player.points that skate_track_corners[i] names. a sample of skate i's
 * track is corners[i][1] and corners[i][2] as they stood. positions[i] holds
 * the track as one polygon of count[i] * 2 vertices. the first half are each
 * sample's corners[i][1], newest first, and the second half each one's
 * corners[i][2], oldest first. alpha[i] runs parallel to positions[i] */
typedef struct SkateTracks {
    Task task;
    Vec3 positions[2][TRACK_VERTICES];
    unsigned alpha[2][TRACK_VERTICES];
    Vec3 corners[2][4];
    unsigned count[2];
} SkateTracks;

/* a copy of a track that stopped growing. it moves by position_delta of the
 * skater that player_id names. life counts its ticks down from 3 seconds.
 * opacity, in 256ths, scales alpha over its last second */
typedef struct {
    Task task;
    Vec3 positions[TRACK_VERTICES];
    unsigned alpha[TRACK_VERTICES];
    unsigned count; /* vertices, where SkateTracks.count counts samples */
    int life, opacity, player_id;
} FadingTrack;

/* arg is the skate whose track init copies from the parent SkateTracks */
void init_fading_track(Task *, void *);
void update_fading_track(Task *);

/* corners takes the skates' quads each tick. skate i's track gains a sample on
 * each motion frame skate_track_frames[i] sets. it gains one only while the
 * skater's motion is ACTION_SKATE or ACTION_SPRINT. the skater must also move
 * faster than 10 km/h. each sample moves the track by position_delta. a track
 * ends on any tick it gains no sample. a full track, of TRACK_MAX_SAMPLES
 * samples, gains none. an ended track of two samples or more becomes a
 * FadingTrack under this task. the FadingTrack takes a free ID from
 * TASK_PLAYER_EFFECT_FIRST to TASK_PLAYER_EFFECT_LAST, and without one the
 * track is lost. the skate's next track starts empty */
void update_skate_tracks(Task *task);
/* the original's draws take their task as a SkateTracks * or a FadingTrack *.
 * their callers cast them to TaskCallback. the port's draws take the Task *
 * a TaskCallback is called with */
#ifdef __MWERKS__
void draw_skate_tracks(SkateTracks *skates);
void draw_fading_track(FadingTrack *trail);
#else
void draw_skate_tracks(Task *task);
void draw_fading_track(Task *task);
#endif

#endif
