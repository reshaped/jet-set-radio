/* a PLAY image holds its skaters' models, motions, collision trees and trick
 * lists. a PTEX image holds their texture lists */
#ifndef JGR_PLAYER_ASSETS_H
#define JGR_PLAYER_ASSETS_H

#include "archives/buffers.h"
#include "archives/relocate.h"
#include "textures/texture.h"

enum { PLAY = 0x59414c50, PTEX = 0x58455450 };

enum PlayerResourceType {
    PLAYER_PRIMARY_MODEL = 1,
    PLAYER_SECONDARY_MODEL,
    PLAYER_PRIMARY_MOTIONS,
    PLAYER_SECONDARY_MOTIONS,
    PLAYER_COLLISION_TREE,
    PLAYER_GRAFFITI_TARGET,
    PLAYER_KEY_LIST
};

enum {
    PLAYER_ASSET_SETS = 6,
    PLAYER_ASSET_VARIANTS = 3,
    PLAYER_SET_SIZE = 1 + PLAYER_ASSET_VARIANTS,
    PLAYER_MOTION_COUNT = 176,
    PLAYER_EXTRA_MOTION_COUNT = 3
};

typedef struct {
    unsigned type;
    union {
        void *data;
        Model *model;
        Motion **motions;
        struct CollisionModel *collision;
        struct StageObject *target;
        KeyAsset **keys;
    } ref;
} PlayerResource;

typedef struct {
    int id;
    Model *models[PLAYER_ASSET_SETS][PLAYER_SET_SIZE];
    Motion **motions, **extra_motions;
    struct CollisionModel *collision, *extra_collision;
    struct StageObject *target;
    int *trick_lists[4];
    KeyAsset **keys;
} PlayerAssets;

typedef struct PlayerFile {
    unsigned magic;
    PlayerResource *resources;
    PlayerAssets *players;
} PlayerFile;

typedef struct {
    int id;
    TextureList *textures[PLAYER_ASSET_SETS][PLAYER_SET_SIZE];
} PlayerTextures;

typedef TextureBinding TextureResource;

typedef struct PlayerTextureFile {
    unsigned magic;
    TextureResource *resources;
    PlayerTextures *players;
} PlayerTextureFile;

/* where the four skater slots hold their PLAY and PTEX images. a null ends
 * each list. find_player_assets and find_player_textures pass over a slot
 * whose image lacks its magic */
extern PlayerFile *player_files[];
extern PlayerTextureFile *player_texture_files[];

/* rewrite a PLAY image's offsets as addresses, in place, once per image. a
 * zero type or a null payload ends the resources, and a negative ID ends the
 * skaters. the original never returns on a wrong magic, a null pointer in a
 * skater, or a motions record with no model record of its kind before it */
#ifdef NONMATCHING
/* bytes is the size of the image's AFS member, without sector padding. the
 * port clears magic and returns where the original never returns. it does the
 * same where a table or a payload reaches past bytes. it leaves a null file
 * untouched, and an image shorter than its magic */
void relocate_player(PlayerFile *file, int bytes);
#else
void relocate_player(PlayerFile *file);
#endif
/* rewrite a PTEX image's offsets as addresses, in place, and return its
 * resource table. a null list ends the resources. only set 5 may hold a null
 * texture list. the original never returns on a wrong magic, or on a null list
 * in another set. the port returns null for both. it also returns null for a
 * null file, resource table or skater table. it returns null too for a list
 * with a count but no images or no textures. it clears the magic of a file it
 * fails partway through */
TextureResource *relocate_player_textures(PlayerTextureFile *file);

/* a motion list has count entries, and a null entry stays null. a key list
 * ends at its null entry */
void relocate_motion_list(Model *model, Motion **motions, AssetAddress old_base,
                          AssetAddress base, unsigned count);
void relocate_key_list(KeyAsset **list, AssetAddress old_base,
                       AssetAddress base);
/* the skater with this ID, from the first slot whose image holds one.
 * find_player_assets and find_player_textures never return when no slot's
 * image does */
PlayerAssets *find_player_assets(int id);
PlayerTextures *find_player_textures(int id);

typedef struct {
    unsigned magic;
    TextureResource *resources;
    unsigned count;
    TextureList **lists;
} EffectTextureFile;

#define EFFECT_TEXTURES ((EffectTextureFile *)PLAYER_EFFECT_TEXTURES)
#define EFTX 0x58544645

/* rewrite the EFTX image's offsets as addresses, in place, and return its
 * resource table. relocate it once, before the first effect_texture. it never
 * returns on a wrong magic */
TextureResource *relocate_effect_textures(void);
/* the relocated EFTX image's list at index. nothing checks index against the
 * image's count. it never returns on a wrong magic or a null list */
TextureList *effect_texture(unsigned index);

/* a skater's model in set n: its default, or one of variants 0 to 2. the port
 * returns null for a higher variant, where the original reads past the set.
 * init_player takes sets 0 and 2 as near models, and sets 1 and 3 as their
 * far models. set 4 is its overlay model and set 5 its aux model */
#define MODEL_ACCESS(n)                                                        \
    Model *player_model_##n(int id);                                           \
    Model *player_model_##n##_variant(int id, unsigned variant)
MODEL_ACCESS(0);
MODEL_ACCESS(1);
MODEL_ACCESS(2);
MODEL_ACCESS(3);
MODEL_ACCESS(4);
MODEL_ACCESS(5);
#undef MODEL_ACCESS

/* each result points into the skater's PLAY image, and stays valid until its
 * slot loads another */
Motion **player_motions(int id);
Motion **player_extra_motions(int id);
struct CollisionModel *player_collision_tree(int id);
struct CollisionModel *player_extra_collision_tree(int id);
struct StageObject *player_target_object(int id);

/* each trick list maps a grind group or an air trick to the index award_trick
 * takes. the alt lists apply while Player.alternate_tricks is set */
int *player_grind_list(int id);
int *player_alt_grind_list(int id);
int *player_air_list(int id);
int *player_alt_air_list(int id);
KeyAsset **player_keys(int id);

#define TEXTURE_ACCESS(n)                                                      \
    TextureList *player_texture_##n(int id);                                   \
    TextureList *player_texture_##n##_variant(int id, unsigned variant)
TEXTURE_ACCESS(0);
TEXTURE_ACCESS(1);
TEXTURE_ACCESS(2);
TEXTURE_ACCESS(3);

/* set 4's variant lists have no accessor */
TextureList *player_texture_4(int id);
TEXTURE_ACCESS(5);
#undef TEXTURE_ACCESS

#endif
