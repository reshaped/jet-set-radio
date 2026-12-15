#ifndef JGR_MOTION_ANGLES_H
#define JGR_MOTION_ANGLES_H

/* an angle is in 1/65536 turns */
enum {
    ANGLE_MASK = 0xffff,
    ANGLE_MAX_SIGNED = 0x7fff,
    ANGLE_QUARTER_TURN = 0x4000,
    ANGLE_HALF_TURN = 0x8000,
    ANGLE_FULL_TURN = 0x10000,
    ANGLE_SIGN_EXTEND = -0x10000
};
#define DEGREES_PER_TURN 360.0F

/* signed_angle reads angle's low 16 bits as signed, -32768 to 32767. the
 * other two give the turn from their first angle to their second, the short
 * way. it lies in the same range */
int signed_angle(int angle);
int signed_angle_difference(int from, int to);
int angle_delta(int angle, int target);
/* each moves its first angle by step toward target, the short way.
 * approach_angle returns target once it is less than step away. step_angle
 * returns it once it is at most step away. approach_angle masks angle and
 * target to 16 bits, but not its result. so a step across 0 can return a
 * value outside 0 to 65535. step_angle masks nothing */
int approach_angle(int angle, int target, int step);
int step_angle(int current, int target, int step);
/* njSin, njCos and njTan take an angle in 1/65536 turns. game_acos returns
 * one, 0 to 32768, for a cosine from -1 to 1 */
float njSin(int angle);
float njCos(int angle);
float njTan(int angle);
int game_acos(float cosine);

#endif
