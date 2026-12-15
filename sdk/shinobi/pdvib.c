/* the vibration library. a pack is a device with KDD_FUNC_VIBRATION. these
 * calls start its units' vibrations, set their stop times and read their
 * descriptions */
#include <kaede.h>
#include <sg_pdvib.h>
#include <sg_xpt.h>
#include <shinobi.h>
#ifdef NONMATCHING
#include <string.h>
#endif

/* a vibration's first byte and a description's both hold the unit's number
 * in their high four bits */
#define UNIT_SHIFT 4
#define UNIT_MASK 15

/* a block of stop times, as pdVibSetStopTime writes one to a pack. a mask of
 * the units comes first, STOP_MASK_SIZE bytes, high byte first. a byte of
 * time for each unit follows, in the caller's order. the block is
 * STOP_BLOCK_WORDS words of WORD_SIZE bytes, which hold the mask and 18
 * times. pdVibSetStopTime doesn't check num against that */
#define STOP_MASK_SIZE 2
#define STOP_BLOCK_WORDS 5
#define WORD_SIZE 4

/* a vibration, as pdVibStart packs one for a set-condition command:
 *
 *   byte 0  the unit's number, and PDD_VIB_FLAG_CONTINUOUS
 *   byte 1  the FLAG_INC flags, and the power: a positive power in
 *           POWER_POSITIVE, or a negative power's magnitude in POWER_NEGATIVE
 *   byte 2  the frequency
 *   byte 3  inc under a FLAG_INC flag, and otherwise 0
 *
 * pdVibStart's buffer holds VIBRATIONS_MAX vibrations, and the call doesn't
 * check numunits against that */
#define VIBRATION_SIZE 4
#define VIBRATIONS_MAX 16
#define POWER_POSITIVE 0x70
#define POWER_POSITIVE_SHIFT 4
#define POWER_NEGATIVE 0x07
/* the two flags pdVibStart sends in byte 1. under either, it also sends inc.
 * under neither, a power of 1 or -1 goes out as 2 or -2 */
#define FLAG_INC (PDD_VIB_FLAG_EXHALATION | PDD_VIB_FLAG_CONVERGENCE)
/* pdVib 1.02 stores a frequency as it is. pdVib 2.01 raises one below
 * FREQ_MIN to FREQ_MIN, both in a vibration and in a unit's min_freq. it
 * leaves max_freq alone, so a raised min_freq can pass max_freq */
#ifdef PDVIB_1_02
#define SET_FREQUENCY(dest, src) ((dest) = (src))
#else
#define FREQ_MIN 15
#define SET_FREQUENCY(dest, src)                                               \
    {                                                                          \
        if ((src) < FREQ_MIN) {                                                \
            (dest) = FREQ_MIN;                                                 \
        } else {                                                               \
            (dest) = (src);                                                    \
        }                                                                      \
    }
#endif

/* a device's recvdata after a media information command. description is four
 * bytes on one unit:
 *
 *   byte 0  the unit's number, its position in the two bits from
 *           POSITION_SHIFT, and its axis in the low two
 *   byte 1  the four ENABLE bits, and in FREQ_FORM the form of bytes 2 and 3
 *   bytes 2 and 3  the unit's frequencies, by the form */
struct vib_media_info {
    Uint32 unk_00[2];
    Uint8 description[4];
};
#define POSITION_SHIFT 2
#define POSITION_MASK 3
#define AXIS_MASK 3
/* pdVibSetUnitInfo stores each ENABLE bit, as 1 or 0, in the PDS_VIBUNITINFO
 * field of the same name */
#define POW_ENABLE 0x80
#define CONT_ENABLE 0x40
#define DIR_ENABLE 0x20
#define WAVE_ENABLE 0x10
#define FREQ_FORM 0x0f
/* the forms. under FREQ_FORM_RANGE, byte 2 is the unit's minimum frequency
 * and byte 3 its maximum. under FREQ_FORM_ONE, byte 2 is both. under
 * FREQ_FORM_ZERO, both are 0. under any other form, pdVibSetUnitInfo stores
 * FREQ_UNKNOWN for both */
#define FREQ_FORM_RANGE 0
#define FREQ_FORM_ONE 1
#define FREQ_FORM_ZERO 15
#define FREQ_UNKNOWN 0xff

/* what the library keeps for a port: a walk of its pack's units, and what
 * pdVibGetUnitInfoCallback reads */
struct vib_port {
    /* pdVibEnumerateUnit sets it. each answer to the walk's requests clears
     * it, as does Kaede's refusal of the first. a call that finds no pack
     * leaves it set */
    Bool busy;
    /* where pdVibGetUnitInfoCallback stores a description.
     * pdVibEnumerateUnit sets it to null, and nothing else sets it */
    PDS_VIBUNITINFO *unit_info;
    Uint32 param; /* pdVibEnumerateUnit's param, for info_func and enum_func */
    /* what pdVibGetUnitInfoCallback calls, unless it is null.
     * pdVibEnumerateUnit sets it to null, and nothing else sets it */
    PD_VIBCALLBACK info_func;
    /* pdVibEnumerateUnit's func, which pdVibEnumUnitCallback calls for each
     * unit */
    PD_VIBENUMUNITCALLBACK enum_func;
    Uint32 unit; /* the unit the walk last asked for, from 1 */
    /* the pack's unit counts, as pdVibEnumerateUnit read them */
    PDS_VIBINFO info;
};

/* the library exports these three functions, the build stamp and pdgVib, which
 * no header declares */
/* NOLINTBEGIN(misc-use-internal-linkage) */
Sint32 pdVibSetUnitInfo(Sint32 device, Sint32 seqno, const KDS_DEVICE *dev,
                        const KDS_DEVICEINFO *info, PDS_VIBUNITINFO *unit_info,
                        Uint32 *unit);
void pdVibGetUnitInfoCallback(Sint32 device, Sint32 seqno, KDS_DEVICE *dev,
                              KDS_DEVICEINFO *info);
void pdVibEnumUnitCallback(Sint32 device, Sint32 seqno, KDS_DEVICE *dev,
                           KDS_DEVICEINFO *info);

#ifdef PDVIB_1_02
const char pdgVibBuild[] = "\npdVib Ver 1.02 Build:Apr 26 1999 16:55:32\n";
#else
const char pdgVibBuild[] = "\npdVib Ver 2.01 Build:Feb 15 2000 12:20:25\n";
#endif
struct vib_port pdgVib[KDD_DEV_MAX];
/* NOLINTEND(misc-use-internal-linkage) */
/* each port's root port: the port of the controller on the same connector */
static const Uint8 vib_root_ports[KDD_DEV_MAX] = {
    PDD_PORT_A0, PDD_PORT_A0, PDD_PORT_A0, PDD_PORT_A0, PDD_PORT_A0,
    PDD_PORT_A0, PDD_PORT_B0, PDD_PORT_B0, PDD_PORT_B0, PDD_PORT_B0,
    PDD_PORT_B0, PDD_PORT_B0, PDD_PORT_C0, PDD_PORT_C0, PDD_PORT_C0,
    PDD_PORT_C0, PDD_PORT_C0, PDD_PORT_C0, PDD_PORT_D0, PDD_PORT_D0,
    PDD_PORT_D0, PDD_PORT_D0, PDD_PORT_D0, PDD_PORT_D0,
};
/* a connector faces one of CONNECTOR_DIRECTIONS directions. vib_directions
 * holds pdVibGetDirection's result for each pair. its row is the
 * controller's connector direction for the pack's socket. its column is the
 * pack's own first connector direction */
#define CONNECTOR_DIRECTIONS 4
static const Uint8 vib_directions[CONNECTOR_DIRECTIONS *
                                  CONNECTOR_DIRECTIONS] = {
    PDD_VIB_DIRECTION_FLIP,  PDD_VIB_DIRECTION_NORMAL, PDD_VIB_DIRECTION_LEFT,
    PDD_VIB_DIRECTION_RIGHT, PDD_VIB_DIRECTION_NORMAL, PDD_VIB_DIRECTION_FLIP,
    PDD_VIB_DIRECTION_RIGHT, PDD_VIB_DIRECTION_LEFT,   PDD_VIB_DIRECTION_RIGHT,
    PDD_VIB_DIRECTION_LEFT,  PDD_VIB_DIRECTION_FLIP,   PDD_VIB_DIRECTION_NORMAL,
    PDD_VIB_DIRECTION_LEFT,  PDD_VIB_DIRECTION_RIGHT,  PDD_VIB_DIRECTION_NORMAL,
    PDD_VIB_DIRECTION_FLIP,
};

Sint32 pdVibIsReady(Uint32 port)
{
    const KDS_DEVICEINFO *info;

    info = kdGetDeviceInfo(port);
    return (info->function & KDD_FUNC_VIBRATION) ? 1 : 0;
}

Sint32 pdVibSetStopTime(Uint32 port, Uint8 *unit, Uint8 *time, Uint32 num)
{
    Uint32 block[STOP_BLOCK_WORDS];
    Uint8 *to;
    Uint16 units;
    Uint32 i;
    Uint32 words;
    Sint32 err;

    if (!pdVibIsReady(port)) {
        return PDD_VIBERR_NO_VIBRATOR;
    }
    block[0] = block[1] = block[2] = block[3] = block[4] = 0;
    to = (Uint8 *)block;
    units = 0;
    for (i = 0; i < num; i++) {
        units |= 1 << *unit++;
    }
    *to++ = units >> 8;
    *to++ = units;
    for (i = 0; i < num; i++) {
        *to++ = *time++;
    }
    words = num + STOP_MASK_SIZE;
    words = (words + WORD_SIZE - 1) / WORD_SIZE;
    err = kdSetBlockWrite(port, KDD_FUNC_VIBRATION, 0, 0, 0, block, words);
    if (err < 0) {
        return PDD_VIBERR_BUSY;
    }
    return PDD_VIBERR_OK;
}

Sint32 pdVibStart(Uint32 port, const PDS_VIBPARAM *param, Uint32 numunits)
{
    Uint8 condition[VIBRATIONS_MAX * VIBRATION_SIZE];
    Uint8 *to;
    Uint32 i;
    Sint8 power;
    Uint8 level;
    Uint8 flag;
    Sint32 err;

    if (!pdVibIsReady(port)) {
        return PDD_VIBERR_NO_VIBRATOR;
    }
    to = condition;
    for (i = 0; i < numunits; i++, param++) {
        flag = param->flag;
        *to++ = (param->unit << UNIT_SHIFT) | (flag & PDD_VIB_FLAG_CONTINUOUS);
        power = param->power;
        if (!(flag & FLAG_INC)) {
            if (power == 1) {
                power = 2;
            }
            if (power == -1) {
                power = -2;
            }
        }
        if (power > 0) {
            level = (power << POWER_POSITIVE_SHIFT) & POWER_POSITIVE;
        } else if (power < 0) {
            level = -power & POWER_NEGATIVE;
        } else {
            level = 0;
        }
        level |= flag & FLAG_INC;
        *to++ = level;
        SET_FREQUENCY(*to++, param->freq);
        *to++ = (flag & FLAG_INC) ? param->inc : 0;
    }
    err = kdSetSetCondition(port, KDD_FUNC_VIBRATION, condition, numunits);
    if (err < 0) {
        return PDD_VIBERR_BUSY;
    }
    return PDD_VIBERR_OK;
}

Sint32 pdVibGetInfo(Uint32 port, PDS_VIBINFO *info)
{
    KDS_VIBRATIONINFO vib;
    Sint32 err;

    err = kdDevGetVibrationInfo(&vib, kdGetDeviceInfo(port));
    if (err < 0) {
        return PDD_VIBERR_NO_VIBRATOR;
    }
    info->units = vib.vn;
    info->se_units = vib.se;
    return PDD_VIBERR_OK;
}

/* set *unit_info from dev's response to a media information command, and
 * return PDD_VIBERR_OK. *unit gets the unit's number, unless unit is null.
 * where info lacks KDD_FUNC_VIBRATION or the response isn't
 * KDD_RES_DATATRANSFER, the call stores nothing and returns
 * PDD_VIBERR_NO_VIBRATOR. device and seqno go unread */
Sint32 pdVibSetUnitInfo(Sint32 device, Sint32 seqno, const KDS_DEVICE *dev,
                        const KDS_DEVICEINFO *info, PDS_VIBUNITINFO *unit_info,
                        Uint32 *unit)
{
    const Uint8 *data;
    Uint8 can;
    Sint32 err;

    if (!(info->function & KDD_FUNC_VIBRATION) ||
        dev->response != KDD_RES_DATATRANSFER) {
        err = PDD_VIBERR_NO_VIBRATOR;
    } else {
        data = ((const struct vib_media_info *)dev->recvdata)->description;
        if (unit != NULL) {
            *unit = (data[0] >> UNIT_SHIFT) & UNIT_MASK;
        }
        can = data[1];
        unit_info->position = (data[0] >> POSITION_SHIFT) & POSITION_MASK;
        unit_info->axis = data[0] & AXIS_MASK;
        unit_info->pow_enable = (can & POW_ENABLE) ? 1 : 0;
        unit_info->cont_enable = (can & CONT_ENABLE) ? 1 : 0;
        unit_info->dir_enable = (can & DIR_ENABLE) ? 1 : 0;
        unit_info->wave_enable = (can & WAVE_ENABLE) ? 1 : 0;
        switch (can & FREQ_FORM) {
        case FREQ_FORM_RANGE:
            SET_FREQUENCY(unit_info->min_freq, data[2]);
            unit_info->max_freq = data[3];
            break;
        case FREQ_FORM_ONE:
            SET_FREQUENCY(unit_info->min_freq, data[2]);
            unit_info->max_freq = data[2];
            break;
        case FREQ_FORM_ZERO:
            unit_info->min_freq = 0;
            unit_info->max_freq = 0;
            break;
        default:
            unit_info->min_freq = FREQ_UNKNOWN;
            unit_info->max_freq = FREQ_UNKNOWN;
            break;
        }
        err = PDD_VIBERR_OK;
    }
    return err;
}

/* a Kaede callback for a media information command. it has pdVibSetUnitInfo
 * store the description through the port's unit_info, and passes the result
 * to the port's info_func. while info_func is null, it does nothing.
 * nothing registers it */
void pdVibGetUnitInfoCallback(Sint32 device, Sint32 seqno, KDS_DEVICE *dev,
                              KDS_DEVICEINFO *info)
{
    struct vib_port *vib = &pdgVib[device];
    Sint32 err;

    if (vib->info_func != NULL) {
        err = pdVibSetUnitInfo(device, seqno, dev, info, vib->unit_info, NULL);
        vib->info_func(err, vib->param);
    }
}

/* Kaede's callback for each request of a walk. it passes the unit's
 * description, or the failure to get one, to the port's enum_func. after a
 * description, it asks for the next unit's, up to the pack's unit count */
void pdVibEnumUnitCallback(Sint32 device, Sint32 seqno, KDS_DEVICE *dev,
                           KDS_DEVICEINFO *info)
{
    struct vib_port *vib = &pdgVib[device];
    Uint32 unit;
    PDS_VIBUNITINFO unit_info;
    Sint32 err;

#ifdef NONMATCHING
    /* the GCC port sets err, unit and unit_info first. the original can
     * leave them unset, as the @bugs below say */
    err = PDD_VIBERR_OK;
    unit = vib->unit;
    memset(&unit_info, 0, sizeof(unit_info));
#endif
    /* @bug a pdVibEnumerateUnit during the walk replaces the enum_func, param
     * and unit its later answers read. busy, cleared at each answer, doesn't
     * stop it */
    vib->busy = FALSE;
    /* NOLINTNEXTLINE(clang-diagnostic-sometimes-uninitialized) */
    if (vib->enum_func != NULL) {
        err = pdVibSetUnitInfo(device, seqno, dev, info, &unit_info, &unit);
        /* @bug where pdVibSetUnitInfo fails, unit and unit_info are never
         * set, and enum_func gets whatever the stack held in them */
        vib->enum_func(unit, err, &unit_info, vib->param);
    }
    /* @bug with no enum_func, err is never set, and this test reads whatever
     * the stack held */
    if (err == PDD_VIBERR_OK && vib->info.units > vib->unit) {
        vib->unit++;
        /* the result goes unread. where Kaede refuses the request, the walk
         * ends, and enum_func gets no more calls */
        kdSetGetMediaInfoEx(device, KDD_FUNC_VIBRATION, vib->unit,
                            pdVibEnumUnitCallback);
    }
}

Sint32 pdVibEnumerateUnit(Uint32 port, PD_VIBENUMUNITCALLBACK func,
                          Uint32 param)
{
    struct vib_port *vib = &pdgVib[port];
    Sint32 err;

    if (vib->busy) {
        err = PDD_VIBERR_BUSY;
    } else {
        vib->busy = TRUE;
        vib->unit_info = NULL;
        vib->param = param;
        vib->info_func = NULL;
        vib->enum_func = func;
        vib->unit = 1;
        err = pdVibGetInfo(port, &vib->info);
        /* @bug where the port has no pack, nothing clears busy. every later
         * pdVibEnumerateUnit for the port returns PDD_VIBERR_BUSY */
        if (err >= 0) {
            err = kdSetGetMediaInfoEx(port, KDD_FUNC_VIBRATION, 1,
                                      pdVibEnumUnitCallback);
            if (err < 0) {
                vib->busy = FALSE;
                err = PDD_VIBERR_BUSY;
            } else {
                err = PDD_VIBERR_OK;
            }
        }
    }
    return err;
}

Sint32 pdVibGetDirection(Uint32 port)
{
    const KDS_DEVICEINFO *root;
    const KDS_DEVICEINFO *vib;
    Sint32 socket;

    root = kdGetDeviceInfo(vib_root_ports[port]);
    vib = kdGetDeviceInfo(port);
    switch (port) {
    case PDD_PORT_A2:
    case PDD_PORT_B2:
    case PDD_PORT_C2:
    case PDD_PORT_D2:
        socket = 1;
        break;
    default:
        socket = 0;
        break;
    }
    return vib_directions[(CONNECTOR_DIRECTIONS * root->connector_dir[socket]) +
                          vib->connector_dir[0]];
}
