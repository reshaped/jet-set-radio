#include "archives/buffers.h"
#include "runtime.h"
#include "save/settings.h"
#include "save/backup.h"
#ifdef NONMATCHING
#include <string.h>
#endif

/* the key starts as SHUFFLE_BYTES random displacements, each a byte from 1
 * to 254 read as signed. for each byte i, the displacement of lane
 * i % SHUFFLE_BYTES gives a partner, wrapped within SETTINGS_BYTES. byte i
 * moves to the partner, and the XOR of the two takes its place. then the
 * lane's displacement rotates left 3 bits. the key the payload ends with is
 * each lane's last displacement */
void *encode_settings(void)
{
    signed char shuffle[SHUFFLE_BYTES];
    int i, lane, partner;
    unsigned char value;
    int bytes;
    unsigned char *out;

    for (i = 0; i < (long)SHUFFLE_BYTES; i++) {
#ifdef NONMATCHING
        shuffle[i] =
            (signed char)((int)((rand() & 0x7fff) / RAND_RANGE * 254.0F) + 1);
#else
        shuffle[i] = (int)(rand() / RAND_RANGE * 254.0F) + 1;
#endif
    }
    bytes = SETTINGS_BYTES;
    out = save_buffer;
    njMemCopy(out, &game_settings, bytes);
    for (i = 0; i < (unsigned)SETTINGS_BYTES; i++) {
        lane = i % SHUFFLE_BYTES;
        partner = i + shuffle[lane];
        if (partner < 0) {
            partner += (unsigned)SETTINGS_BYTES;
        } else if (partner >= (unsigned)SETTINGS_BYTES) {
            partner -= (unsigned)SETTINGS_BYTES;
        }
        value = out[i];
        out[i] = out[partner] ^ value;
        out[partner] = value;
        shuffle[lane] = (((unsigned)(int)shuffle[lane] << 3) & 0xf8) |
                        ((shuffle[lane] >> 5) & 7);
    }
    njMemCopy(out + bytes, shuffle, SHUFFLE_BYTES);
    return save_buffer;
}

/* run encode_settings' steps backward, from the last byte down. each lane's
 * displacement rotates right 3 bits before its use, which undoes the
 * rotation after it */
void decode_settings(void *data)
{
    signed char shuffle[SHUFFLE_BYTES];
    int i, partner, lane;
    unsigned char value;
    unsigned char *in = data;

    njMemCopy(shuffle, in + SETTINGS_BYTES, SHUFFLE_BYTES);
    for (i = 0; i < (long)SHUFFLE_BYTES; i++) {
        if (!shuffle[i]) {
#ifdef NONMATCHING
            memset(in, 0, sizeof(int));
#else
            *(int *)in = 0;
#endif
            return;
        }
    }
    for (i = SETTINGS_BYTES - 1L; i >= 0L; --i) {
        lane = i % SHUFFLE_BYTES;
        shuffle[lane] =
            ((shuffle[lane] >> 3) & 31) | ((shuffle[lane] * 32) & 0xe0);
        partner = i + shuffle[lane];
        if (partner < 0) {
            partner += SETTINGS_BYTES;
        } else if (partner >= (unsigned)SETTINGS_BYTES) {
            partner -= SETTINGS_BYTES;
        }
        value = in[i];
        in[i] = in[partner];
        in[partner] = in[i] ^ value;
    }
}
