/* the vibration pack library. a pack is a device with Kaede's vibration
 * function, and its units are what vibrate. port is the pack's device
 * number, a PDD_PORT_ value */
#ifndef SG_PDVIB_H
#define SG_PDVIB_H
#include <sg_xpt.h>

/* what a call returns. PDD_VIBERR_BUSY means Kaede didn't queue the call's
 * command. PDD_VIBERR_NO_VIBRATOR means port holds no pack */
#define PDD_VIBERR_OK 0
#define PDD_VIBERR_BUSY (-1)
#define PDD_VIBERR_NO_VIBRATOR (-2)

/* a pack's orientation, as pdVibGetDirection returns it */
#define PDD_VIB_DIRECTION_NORMAL 0
#define PDD_VIB_DIRECTION_FLIP 1
#define PDD_VIB_DIRECTION_LEFT 2
#define PDD_VIB_DIRECTION_RIGHT 3

/* PDS_VIBPARAM's flag bits. under PDD_VIB_FLAG_EXHALATION or
 * PDD_VIB_FLAG_CONVERGENCE, pdVibStart sends a vibration's inc, and its
 * power as it is */
#define PDD_VIB_FLAG_CONTINUOUS (1 << 0)
#define PDD_VIB_FLAG_EXHALATION (1 << 3)
#define PDD_VIB_FLAG_CONVERGENCE (1 << 7)

/* a vibration for one unit of a pack */
typedef struct {
    Uint8 unit; /* the unit's number, whose low 4 bits go to the pack */
    Uint8 flag; /* PDD_VIB_FLAG_ bits */
    /* -7 to 7. a positive power and a negative one go to the pack in
     * separate fields. each field holds 3 bits of magnitude. without
     * PDD_VIB_FLAG_EXHALATION or PDD_VIB_FLAG_CONVERGENCE, 1 goes as 2 and -1
     * as -2 */
    Sint8 power;
    Uint8 freq; /* a freq below 15 goes as 15 */
    /* inc goes as 0 without PDD_VIB_FLAG_EXHALATION or
     * PDD_VIB_FLAG_CONVERGENCE */
    Uint8 inc;
    Uint8 reserved[3];
} PDS_VIBPARAM;

/* a pack's unit counts, the vn and se bytes of its vibration function data */
typedef struct {
    Uint8 units;
    Uint8 se_units;
} PDS_VIBINFO;

/* a unit's description, from its media info. position and axis are each 0
 * to 3, and each enable is 1 or 0 */
typedef struct {
    Uint8 position;
    Uint8 axis;
    Uint8 pow_enable;
    Uint8 cont_enable;
    Uint8 dir_enable;
    Uint8 wave_enable;
    /* the unit's frequencies. a min_freq below 15 is given as 15. both are
     * 0xff where the description's form is one the library doesn't know */
    Uint8 min_freq;
    Uint8 max_freq;
} PDS_VIBUNITINFO;

typedef Sint32 (*PD_VIBCALLBACK)(Sint32 stat, Uint32 param);
/* what pdVibEnumerateUnit calls for each unit. with a stat of
 * PDD_VIBERR_OK, *info describes unit. any other stat means the request for
 * a description failed. *info lasts only for the call. the call is made from
 * a Kaede callback, with every interrupt masked. its result is ignored */
/* @bug after a failed request, the original passes unit and *info unset */
typedef Sint32 (*PD_VIBENUMUNITCALLBACK)(Uint32 unit, Sint32 stat,
                                         PDS_VIBUNITINFO *info, Uint32 param);

/* the calls for one unit. pdVibMxIsReady is pdVibIsReady. pdVibMxStart
 * starts the one vibration at param. pdVibMxStop sends unit 1 a vibration of
 * power 0. pdVibMxSetStopTime writes unit 1's stop time, as pdVibSetStopTime
 * would */
Sint32 pdVibMxIsReady(Uint32 port);
Sint32 pdVibMxSetStopTime(Uint32 port, Uint32 time);
Sint32 pdVibMxStart(Uint32 port, const PDS_VIBPARAM *param);
Sint32 pdVibMxStop(Uint32 port);

/* 1 when port's device has the vibration function, and 0 otherwise */
Sint32 pdVibIsReady(Uint32 port);
/* a PDD_VIB_DIRECTION_ value, from the connector directions of port's device
 * and of its socket on the controller. nothing checks that port holds a
 * pack */
Sint32 pdVibGetDirection(Uint32 port);
/* write the stop times of num units to the pack as one block. unit[i] is a
 * unit's number, 0 to 15, and time[i] its time. the block opens with a
 * 16-bit mask of the units, high byte first. a byte of time for each unit
 * follows. num must be 18 or fewer, unchecked */
Sint32 pdVibSetStopTime(Uint32 port, Uint8 *unit, Uint8 *time, Uint32 num);
/* start numunits vibrations, the PDS_VIBPARAM records at param. numunits
 * must be 16 or fewer, unchecked */
Sint32 pdVibStart(Uint32 port, const PDS_VIBPARAM *param, Uint32 numunits);
/* store the pack's unit counts in *info. it returns PDD_VIBERR_OK, or
 * PDD_VIBERR_NO_VIBRATOR with *info left alone */
Sint32 pdVibGetInfo(Uint32 port, PDS_VIBINFO *info);
/* walk the units of port's pack. the call asks for unit 1's description. as
 * each answer comes, func gets it, with param. after a description, the
 * library asks for the next unit's, up to the pack's unit count. a failed
 * answer ends the walk. so does a request Kaede refuses, with no call to
 * func. func must not be null.
 *
 * it returns PDD_VIBERR_OK once the first request is queued, and
 * PDD_VIBERR_BUSY when Kaede refuses it. it also returns PDD_VIBERR_BUSY
 * until an earlier walk's first answer has come. a call that finds no pack
 * returns PDD_VIBERR_NO_VIBRATOR */
/* @bug once an earlier walk's first answer has come, a new call is taken,
 * though the earlier walk goes on. the two walks then share func, param and
 * their place among the units.
 *
 * after a call that finds no pack, every later call for port returns
 * PDD_VIBERR_BUSY */
Sint32 pdVibEnumerateUnit(Uint32 port, PD_VIBENUMUNITCALLBACK func,
                          Uint32 param);

#endif
