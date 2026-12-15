#ifndef JGR_ARCHIVE_READ_LIST_H
#define JGR_ARCHIVE_READ_LIST_H

#include "archives/buffers.h"
#include "archives/requests.h"

/* the initializer of one of ArchiveRead's two unions, by its first member. SHC
 * accepts the value only bare, and CodeWarrior and GCC get it in braces. SHC
 * builds two of the includers: demos/demo_read.c and event/event_transitions.c
 */
#if defined(__MWERKS__) || defined(__GNUC__)
#define READ_POINTER(value) {value}
#else
#define READ_POINTER(value) value
#endif

/* the entries of a read list, an array of ArchiveRead (requests.h). END_LIST
 * ends a list: its partition is PARTITION_COUNT, one past the last ID. each
 * macro below is one entry, except PLAYER_PAIR, which is a whole list */
#define END_LIST                                                               \
    {PARTITION_COUNT, 0, READ_POINTER(0), READ_POINTER(0), 0, 0, 0, 0}
#define ARCHIVE_MEMBER(part, member, address, textures, group, mode, bank,     \
                       slot)                                                   \
    {PART_##part,                                                              \
     member,                                                                   \
     READ_POINTER((unsigned char *)(address)),                                 \
     READ_POINTER(textures),                                                   \
     group,                                                                    \
     mode,                                                                     \
     bank,                                                                     \
     slot}

#define DATA(part, member, address)                                            \
    ARCHIVE_MEMBER(part, member, address, 0, 0, READ_DATA, 0, 0)
#define TEXTURES(part, member, address, textures, group)                       \
    ARCHIVE_MEMBER(part, member, address, textures, group, READ_TEXTURES, 0, 0)
#define STAGE_TEXTURES(part, member, address, textures, group)                 \
    ARCHIVE_MEMBER(part, member, address, (void *)(textures), group,           \
                   READ_STAGE_TEXTURES, 0, 0)

/* a skater's read list. member + 1 of PLAYER.AFS, a PlayerTextureFile, is
 * read to address. member, a PlayerFile, is then read PLAYER_MODEL_OFFSET
 * bytes above it */
#define PLAYER_PAIR(member, address, group)                                    \
    {ARCHIVE_MEMBER(PLAYER, (member) + 1, address, 0, group,                   \
                    READ_PLAYER_TEXTURES, 0, 0),                               \
     ARCHIVE_MEMBER(PLAYER, member,                                            \
                    (unsigned char *)(address) + PLAYER_MODEL_OFFSET, 0, 0,    \
                    READ_PLAYER, 0, 0),                                        \
     END_LIST}

/* a BANK's member is numbered as in the US and European E_SND_SE.AFS. De
 * La's has one more member, at ADDED_SOUND_MEMBER, so the
 * members from there on are one higher. an ALT_BANK's member is taken as
 * given */
#ifdef JGR_JP
#define ADDED_SOUND_MEMBER 59
#define SOUND_MEMBER(n) ((n) < ADDED_SOUND_MEMBER ? (n) : (n) + 1)
#else
#define SOUND_MEMBER(n) (n)
#endif
/* a sound bank of E_SND_SE.AFS, downloaded to the driver as bank slot of type
 * kind. an ALT_BANK is downloaded as the bank the transition task's bank_slot
 * names, and its slot goes unread */
#define BANK(member, kind, slot)                                               \
    ARCHIVE_MEMBER(E_SND_SE, SOUND_MEMBER(member), 0, 0, 0, READ_BANK, kind,   \
                   slot)
#define ALT_BANK(member, kind, slot)                                           \
    ARCHIVE_MEMBER(E_SND_SE, member, 0, 0, 0, READ_BANK_ALT, kind, slot)

/* the sound driver's bank types, as sdBankDownload takes them. each is a value
 * of the SDK's SDE_DATA_TYPE (sg_sd.h): its four letters as a little-endian
 * word */
enum {
    SOSB = 0x42534f53, /* a shot bank */
    SMSB = 0x42534d53, /* a MIDI sequence bank */
    SMPB = 0x42504d53, /* a MIDI program bank */
    SFPB = 0x42504653, /* an effect program bank */
    SFOB = 0x424f4653 /* an effect output bank */
};

#endif
