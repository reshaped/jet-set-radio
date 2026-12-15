/* a loaded PLAY image holds offsets from its own start in place of pointers.
 * relocate_player rewrites them as addresses */
#include "player/player_assets.h"
#ifdef NONMATCHING
#include "collision/model.h"
#include "stages/stage_targets.h"

/* whether size bytes at offset lie inside an image bytes long. an offset
 * inside the PlayerFile header, or off a pointer-size boundary, never does */
static int fits(AssetAddress offset, unsigned size, unsigned bytes)
{
    return offset >= sizeof(PlayerFile) && offset % sizeof(void *) == 0 &&
           offset <= bytes && size <= bytes - offset;
}

/* whether one resource's payload lies inside the image. every record that a
 * motion or key list names must lie inside it too. a model, a target or a
 * motion may be -1, for missing, and a motion may be null. a type
 * relocate_player has no case for is invalid */
static int valid_resource(const PlayerFile *file, const PlayerResource *entry,
                          unsigned bytes)
{
    const unsigned char *image = (const unsigned char *)file;
    AssetAddress offset = (AssetAddress)entry->ref.data;
    unsigned count, i;

    switch (entry->type) {
    case PLAYER_PRIMARY_MODEL:
    case PLAYER_SECONDARY_MODEL:
        return offset == (AssetAddress)-1 || fits(offset, sizeof(Model), bytes);
    case PLAYER_COLLISION_TREE:
        return fits(offset, sizeof(CollisionModel), bytes);
    case PLAYER_GRAFFITI_TARGET:
        return offset == (AssetAddress)-1 ||
               fits(offset, sizeof(StageObject), bytes);
    case PLAYER_PRIMARY_MOTIONS:
    case PLAYER_SECONDARY_MOTIONS:
        count = entry->type == PLAYER_PRIMARY_MOTIONS
                    ? PLAYER_MOTION_COUNT
                    : PLAYER_EXTRA_MOTION_COUNT;
        if (!fits(offset, count * sizeof(Motion *), bytes)) {
            return 0;
        }
        for (i = 0; i < count; ++i) {
            Motion *motion = ((Motion *const *)(image + offset))[i];
            if (motion && motion != UNUSED_MOTION &&
                !fits((AssetAddress)motion, sizeof(Motion), bytes)) {
                return 0;
            }
        }
        return 1;
    case PLAYER_KEY_LIST:
        while (fits(offset, sizeof(KeyAsset *), bytes)) {
            const KeyAsset *key;
            KeyAsset *const *slot = (KeyAsset *const *)(image + offset);
            AssetAddress address = (AssetAddress)*slot;
            if (!address) {
                return 1;
            }
            if (!fits(address, sizeof(KeyAsset), bytes)) {
                return 0;
            }
            key = (const KeyAsset *)(image + address);
            if (!fits((AssetAddress)key->motion, sizeof(KeyMotion), bytes)) {
                return 0;
            }
            offset += sizeof(KeyAsset *);
        }
        return 0;
    default:
        return 0;
    }
}

/* whether the resource table, each payload in it and the skater table lie
 * inside the image. the zero type or negative skater ID that ends a table
 * needs only that word inside */
static int valid_player_tables(const PlayerFile *file, unsigned bytes)
{
    const unsigned char *image = (const unsigned char *)file;
    AssetAddress offset = (AssetAddress)file->resources;

    for (;;) {
        const PlayerResource *resource;
        if (!fits(offset, sizeof(resource->type), bytes)) {
            return 0;
        }
        resource = (const PlayerResource *)(image + offset);
        if (!resource->type) {
            break;
        }
        if (!fits(offset, sizeof(*resource), bytes)) {
            return 0;
        }
        if (!resource->ref.data) {
            break;
        }
        if (!valid_resource(file, resource, bytes)) {
            return 0;
        }
        offset += sizeof(*resource);
    }

    offset = (AssetAddress)file->players;
    while (fits(offset, sizeof(int), bytes)) {
        const PlayerAssets *player = (const PlayerAssets *)(image + offset);
        if (player->id < 0) {
            return 1;
        }
        if (!fits(offset, sizeof(*player), bytes)) {
            return 0;
        }
        offset += sizeof(*player);
    }
    return 0;
}
#endif

#define ADDRESS(offset) ((void *)((AssetAddress)file + (AssetAddress)(offset)))
/* the original loops forever on a bad image. the port clears magic, and
 * find_player_assets passes over an image without it */
#ifdef NONMATCHING
#define INVALID_PLAYER_FILE()                                                  \
    do {                                                                       \
        file->magic = 0;                                                       \
        return;                                                                \
    } while (0)
#else
#define INVALID_PLAYER_FILE()                                                  \
    for (;;) {                                                                 \
    }
#endif
#define REQUIRED(ptr)                                                          \
    do {                                                                       \
        if (ptr)                                                               \
            (ptr) = ADDRESS(ptr);                                              \
        else                                                                   \
            INVALID_PLAYER_FILE();                                             \
    } while (0)

#pragma opt_common_subs off
#pragma opt_propagation off
#pragma opt_strength_reduction off
#pragma opt_unroll_loops off
#ifdef NONMATCHING
void relocate_player(PlayerFile *file, int bytes)
#else
void relocate_player(PlayerFile *file)
#endif
{
    PlayerResource *resource;
    PlayerAssets *player;
    Model *primary, *secondary;
    unsigned i, offset, type;
    void *payload;
#ifdef NONMATCHING
    if (!file || bytes < (int)sizeof(file->magic)) {
        return;
    }
    if (bytes < (int)sizeof(*file) || file->magic != PLAY ||
        !valid_player_tables(file, bytes)) {
        file->magic = 0;
        return;
    }
#else
    if (file->magic != PLAY) {
        for (;;) {
        }
    }
#endif
    secondary = primary = 0;
    file->resources =
        (void *)((AssetAddress)file->resources + (AssetAddress)file);
    file->players = (void *)((AssetAddress)file->players + (AssetAddress)file);
    resource = file->resources;
    player = file->players;

    for (; (type = resource->type) && (payload = resource->ref.data);
         ++resource) {
        switch (type) {
        case PLAYER_PRIMARY_MODEL:
            relocate_model_ref(&resource->ref.model, 0, (AssetAddress)file);
            if (!primary) {
                primary = resource->ref.model;
            }
            break;
        case PLAYER_SECONDARY_MODEL:
            relocate_model_ref(&resource->ref.model, 0, (AssetAddress)file);
            if (!secondary) {
                secondary = resource->ref.model;
            }
            break;
        case PLAYER_PRIMARY_MOTIONS:
            if (primary) {
                Motion **list =
                    (void *)((AssetAddress)payload + (AssetAddress)file);
                relocate_motion_list(primary, list, 0, (AssetAddress)file,
                                     PLAYER_MOTION_COUNT);
            } else {
                INVALID_PLAYER_FILE();
            }
            break;
        case PLAYER_SECONDARY_MOTIONS:
            if (secondary) {
                Motion **list =
                    (void *)((AssetAddress)payload + (AssetAddress)file);
                relocate_motion_list(secondary, list, 0, (AssetAddress)file,
                                     PLAYER_EXTRA_MOTION_COUNT);
            } else {
                INVALID_PLAYER_FILE();
            }
            break;
        case PLAYER_COLLISION_TREE:
            relocate_collision_ref(&resource->ref.collision, 0,
                                   (AssetAddress)file);
            break;
        case PLAYER_GRAFFITI_TARGET:
            relocate_target_ref(&resource->ref.target, 0, (AssetAddress)file);
            break;
        case PLAYER_KEY_LIST: {
            KeyAsset **list =
                (void *)((AssetAddress)payload + (AssetAddress)file);
            relocate_key_list(list, 0, (AssetAddress)file);
            break;
        }
        }
    }

/* REQUIRED_MODEL does what REQUIRED does. a nonnull offset becomes an
 * address, and a null one makes the file invalid. p holds the model slot, so
 * the test and the address read it once */
#define REQUIRED_MODEL(ptr)                                                    \
    do {                                                                       \
        Model *p = (ptr);                                                      \
        if (p)                                                                 \
            (ptr) = ADDRESS(p);                                                \
        else                                                                   \
            INVALID_PLAYER_FILE();                                             \
    } while (0)
#define MODEL_SET(n)                                                           \
    i = 0;                                                                     \
    offset = i;                                                                \
    do {                                                                       \
        REQUIRED_MODEL(*(Model **)((char *)player->models[n] + offset));       \
        ++i;                                                                   \
        offset += sizeof(Model *);                                             \
    } while (i < PLAYER_SET_SIZE)

    for (; player->id >= 0; ++player) {
        MODEL_SET(0);
        MODEL_SET(2);
        MODEL_SET(4);
        MODEL_SET(5);
        MODEL_SET(1);
        MODEL_SET(3);
        REQUIRED(player->motions);
        REQUIRED(player->extra_motions);
        REQUIRED(player->collision);
        REQUIRED(player->extra_collision);
        REQUIRED(player->target);
        REQUIRED(player->trick_lists[0]);
        REQUIRED(player->trick_lists[1]);
        REQUIRED(player->trick_lists[2]);
        REQUIRED(player->trick_lists[3]);
        REQUIRED(player->keys);
    }
}
