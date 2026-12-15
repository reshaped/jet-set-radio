#ifndef JGR_DEMO_REPLAY_H
#define JGR_DEMO_REPLAY_H

#include "player/player_spawn.h"
#include "task/scene.h"

#define REPLAY_BUFFER 0x8cfe0000

enum { REPLAY_END, REPLAY_SKIP };

/* an entry of the replay buffer: a recording, or a control word in place
 * of its spawns[0]. REPLAY_END ends the replay, and the credits' replay
 * steps past REPLAY_SKIP. an attract buffer must hold no REPLAY_SKIP,
 * which the attract sequence would play as a recording. a recording's
 * spawns[0], the lead skater's, must not be null. the play task's
 * initializers read the entry, which the replay task advances past only
 * once they return */
typedef union {
    int action;
    struct {
        PlayerSpawn *spawns[PLAYER_SLOT_COUNT];
        ViewKey *keys;
    } play;
} ReplayEntry;

/* a panel cue. a side from 0 to 3 is a PanelDirection. a panel slides in
 * from that side once the replay reaches frame, and holds for duration.
 * both count 30 Hz frames. the next cue waits for the panel to leave.
 * PANEL_ADVANCE counts a panel as shown without showing one.
 * PANEL_SELECT_SLOT's frame holds a panel slot, which shows the panels
 * after it. PANEL_END ends the cues */
enum { PANEL_END = -1, PANEL_ADVANCE = 4, PANEL_SELECT_SLOT = 5 };

/* the credits' replay shows its panels from three slots, one capture each */
#define PANEL_SLOTS 3

typedef struct {
    int side, frame, duration;
} ReplayPanel;

/* the task of the attract sequence or the credits' replay. the attract
 * sequence uses entry and selection alone */
typedef struct {
    Task task;
    ReplayEntry *entry;
    SceneSelection *selection;
    int step;
    int reserved[2];
    /* ticks count from the replay's start. slot is the panel slot the cues
     * show from. used counts the panels each slot has shown since its last
     * load */
    int ticks, slot, used[PANEL_SLOTS], next_texture, panel_state;
    ReplayPanel *panel;
    int padding;
} DemoReplay;

/* by panel slot, the TEXTURE_ bit of its capture and the GRF_CREDITS_
 * bank it loads from. slot 0's are C's, 1's B's and 2's A's */
extern int panel_capture_masks[PANEL_SLOTS], panel_banks[PANEL_SLOTS];
/* the credits' panel cues, in order, up to a PANEL_END */
extern ReplayPanel *game_replay_panels;

/* once each panel slot has loaded, the credits' replay plays the
 * recordings at REPLAY_BUFFER in turn. it skips the buffer's first entry.
 * arg is the
 * SceneSelection the play tasks read. at REPLAY_END the replay clears the
 * selection's replay_status, sets display_enabled and deletes itself.
 * REPLAY_BUFFER must hold the recordings until then. destroying the replay
 * releases every capture and hides the letterbox */
void init_demo_replay(Task *, void *);
void update_demo_replay(Task *);
void destroy_demo_replay(Task *);

#endif
