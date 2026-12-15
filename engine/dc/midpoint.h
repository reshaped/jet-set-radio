#ifndef JGR_DC_MIDPOINT_H
#define JGR_DC_MIDPOINT_H

/* nonzero while the midpoint picture draws. a draw callback skips its changes
 * to the game's state then, so a split tick makes them once. game sources
 * include this header, which declares nothing else of the port's */
int port_is_midpoint(void);

#endif
