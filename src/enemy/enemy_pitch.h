#ifndef JGR_ENEMY_PITCH_H
#define JGR_ENEMY_PITCH_H

/* 45 degrees up and 25 degrees down, in 1/65536 turns and as floats */
#define PITCH_UP 0x2000
#define PITCH_UP_F 8192.0F
#define PITCH_DOWN 4551
#define PITCH_DOWN_F 4551.0F

/* the frames of a level pitch and of PITCH_DOWN, and the count between them */
#define PITCH_LEVEL_FRAME 6.0F
#define PITCH_DOWN_FRAME 10
#define PITCH_DOWN_FRAMES 4.0F

/* return the frame for pitch. PITCH_UP or more gives frame 0, and PITCH_DOWN or
 * more below level gives PITCH_DOWN_FRAME. between those the frame is linear on
 * each side of PITCH_LEVEL_FRAME */
static inline float enemy_pitch_frame(int pitch)
{
    float frame;

    pitch &= 0xffff;
    if (pitch <= 0x8000) {
        if (pitch >= PITCH_UP) {
            frame = 0;
        } else {
            float level_frame = PITCH_LEVEL_FRAME;
            float delta = (PITCH_UP - pitch) / PITCH_UP_F;
            frame = level_frame * delta;
        }
    } else {
        if (pitch - 0x10000 <= -PITCH_DOWN) {
            frame = PITCH_DOWN_FRAME;
        } else {
            frame = PITCH_DOWN_FRAME;
            frame -= (pitch + (PITCH_DOWN - 0x10000)) * PITCH_DOWN_FRAMES /
                     PITCH_DOWN_F;
        }
    }
    return frame;
}

#endif
