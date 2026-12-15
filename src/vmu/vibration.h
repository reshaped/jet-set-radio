#ifndef JGR_VMU_VIBRATION_H
#define JGR_VMU_VIBRATION_H

/* the vibration pack's port: PDD_PORT_A2, port A's second expansion socket */
#define VIBRATION_PORT 2

/* these calls drive the vibration pack in port A's second socket. each
 * returns 1, or 0 when it changes nothing. each returns 0 while vibration is
 * off in the game's settings */

/* play pattern, 0 to 23, from the next update, in place of any pattern in
 * progress. strength has no effect: each pattern's pulses set the power.
 * it returns 0 for a pattern out of range, and from stop_vibration until
 * resume_vibration. it also returns 0 when no scene task can own a new
 * vibration task */
int start_vibration(int pattern, float strength);

/* stop the motor and hold the pattern where it is. resume_vibration starts
 * the held pulse again at the next update, with the ticks it had left. both
 * return 0 with no pattern in progress. in the GCC port, a pattern's last
 * stop can wait for a busy pack. both return 0 while it waits */
int stop_vibration(void);
int resume_vibration(void);

#endif
