#ifndef JGR_INPUT_H
#define JGR_INPUT_H

enum { INPUT_PAD_COUNT = 4 };

/* a pad's button bits, the SDK's PDD_DGT_ bits. PAD_R and PAD_L turn on as
 * their trigger reaches 192 and off as it falls to 160 */
enum PadButtons {
    PAD_C = 0x1,
    PAD_B = 0x2,
    PAD_A = 0x4,
    PAD_START = 0x8,
    PAD_UP = 0x10,
    PAD_DOWN = 0x20,
    PAD_LEFT = 0x40,
    PAD_RIGHT = 0x80,
    PAD_Z = 0x100,
    PAD_Y = 0x200,
    PAD_X = 0x400,
    PAD_R = 0x10000,
    PAD_L = 0x20000
};

/* stick_direction's bits. up and down both set STICK_DIR_VERTICAL */
enum {
    STICK_DIR_VERTICAL = 0x01,
    STICK_DIR_NEG_X = 0x04,
    STICK_DIR_POS_X = 0x08
};

/* the angle of a centered stick, since game_angle maps the origin to a
 * quarter turn. a stick pushed straight right reads it too */
enum { STICK_NEUTRAL_ANGLE = 0x4000 };

/* PadButtons masks. held has the buttons down. pressed and released have
 * those that went down and up since the tick before. in De La, held alone
 * also counts C as R and Z as L */
typedef struct {
    unsigned held, pressed, released;
} Buttons;

typedef struct {
    int angle; /* in 1/65536 turns: 0 is up and a quarter turn is right */
    float length; /* the distance from center over 127, capped at 1 */
    int x, y; /* -128 to 127, with positive y down */
} Stick;

/* how far each trigger is pulled, from 0 to 255 */
typedef struct {
    int right, left;
} Triggers;

/* indexed by port, from A at 0. update_peripherals fills them once a tick,
 * before any task runs */
extern Buttons buttons[INPUT_PAD_COUNT];
extern Stick sticks[INPUT_PAD_COUNT];
extern Triggers triggers[INPUT_PAD_COUNT];

/* start the Maple driver on each port's controller and its two expansion
 * sockets, once at startup */
void init_peripherals(void);

/* read each port's controller into buttons, sticks and triggers. a port with
 * no controller reads as no buttons, a centered stick and released triggers */
void update_peripherals(void);

/* the STICK_DIR bits of pad_index's stick, with no dead zone. only a centered
 * stick gives 0 */
unsigned stick_direction(int pad_index);

/* whether port A shows input: a button bit, an off-center stick or a pulled
 * trigger. before the first update_peripherals, the zero-filled stick counts
 * as input, since its angle isn't STICK_NEUTRAL_ANGLE */
#define PORT_A_ACTIVE()                                                        \
    (buttons[0].pressed || buttons[0].released || buttons[0].held ||           \
     sticks[0].angle != STICK_NEUTRAL_ANGLE || sticks[0].length != 0.0F ||     \
     sticks[0].x || sticks[0].y || triggers[0].right || triggers[0].left)

#endif
