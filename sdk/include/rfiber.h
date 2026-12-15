/* fiber servers. a fiber is a function that runs in turn with others, each
 * on its own stack. a server gives its fibers their turns, a pass at a time,
 * and counts its passes in ticks */
#ifndef RFIBER_H
#define RFIBER_H
#include <sg_xpt.h>

struct rf_server;

/* free both servers as they stand, without ending their fibers */
void rfInitSystem(void);
/* destroy each server in use */
void rfExitSystem(void);
/* claim one of the two servers, and return it. fibers is the server's
 * maximum: how many of its ten slots get turns. it returns null when both
 * servers are in use. the port also returns null for a maximum outside 0 to
 * 10, which the original takes */
struct rf_server *rfCreateServer(Sint32 fibers);
/* free each of server's fibers without another turn, and then server */
void rfDestroyServer(struct rf_server *server);
/* create a fiber in server's first free slot, and return the slot's index.
 * the fiber's first turn starts in func, on the size bytes of stack at
 * stack. the port returns -1 when no slot below the server's maximum is
 * free */
/* @bug the original never counts a fiber it creates. so a server with a
 * maximum above 0 never tests as full. its search for a free slot has no
 * bound. the caller must leave one of the ten free. a fiber in a slot at or
 * above the maximum gets no turn */
Sint32 rfCreateFiber(struct rf_server *server, void (*func)(void), void *stack,
                     Uint32 size);
/* rfKillFiber kills a ready fiber, and returns 0. it returns -1 for a fiber
 * that isn't ready. a killed fiber gets no further turn. the server ends it,
 * and then frees its slot, each as a pass reaches it. rfKillFiberLevel kills
 * each ready fiber whose level is level or below. every fiber's level is 0 */
Sint32 rfKillFiber(struct rf_server *server, Sint32 fiber);
void rfKillFiberLevel(struct rf_server *server, Sint32 level);
/* end fiber's sleep: its wake tick becomes server's current tick */
void rfWakeupFiber(struct rf_server *server, Sint32 fiber);
/* run a pass over server's fibers, then advance its tick. the pass gives a
 * turn to each ready fiber whose wake tick has come. a turn lasts until the
 * fiber sleeps or ends. after every turn the pass starts over from the first
 * slot. so a fiber that sleeps for 0 ticks gets another turn in the same
 * pass. the pass also frees each ended fiber, and ends each killed one */
void rfExecFiberServer(struct rf_server *server);
/* each of these ends the running fiber's turn, and is called from a fiber.
 * rfEndFiber ends the fiber, whose slot the pass then frees. rfSleepFiber
 * sleeps until ticks more of the server's ticks have passed. for a ticks
 * below 0 it sleeps until rfWakeupFiber. rfSleepVFiber sleeps for one tick */
void rfEndFiber(void);
void rfSleepFiber(Sint32 ticks);
void rfSleepVFiber(void);

#endif
