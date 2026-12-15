#include "archives/buffers.h"
#include "player/player_assets.h"

#pragma opt_propagation off
#pragma opt_strength_reduction off
void relocate_motion_list(Model *model, Motion **motions, AssetAddress old_base,
                          AssetAddress base, unsigned count)
{
    unsigned i, offset;
    Motion **entry;
    i = 0;
    if (i < count) {
        entry = &motions[i];
        offset = i;
        do {
            if (*(Motion **)((char *)motions + offset)) {
                relocate_motion_ref(model, entry, old_base, base);
            }
            ++i;
            offset += sizeof(Motion *);
            ++entry;
        } while (i < count);
    }
}

#pragma opt_propagation on
#pragma opt_strength_reduction on
void relocate_key_list(KeyAsset **list, AssetAddress old_base,
                       AssetAddress base)
{
    while (*list) {
        relocate_key_asset(list, old_base, base);
        ++list;
    }
}

PlayerFile *player_files[] = {
    (PlayerFile *)(PLAYER_SLOT_0 + PLAYER_MODEL_OFFSET),
    (PlayerFile *)(PLAYER_SLOT_1 + PLAYER_MODEL_OFFSET),
    (PlayerFile *)(PLAYER_SLOT_2 + PLAYER_MODEL_OFFSET),
    (PlayerFile *)(PLAYER_SLOT_3 + PLAYER_MODEL_OFFSET), 0};

PlayerTextureFile *player_texture_files[] = {
    (PlayerTextureFile *)PLAYER_SLOT_0, (PlayerTextureFile *)PLAYER_SLOT_1,
    (PlayerTextureFile *)PLAYER_SLOT_2, (PlayerTextureFile *)PLAYER_SLOT_3, 0};

#pragma opt_common_subs off
PlayerAssets *find_player_assets(int id)
{
    PlayerFile **file, *current;
    PlayerAssets *entry;
    for (file = player_files; (current = *file); ++file) {
        if (current->magic == PLAY) {
            for (entry = current->players; entry->id >= 0; ++entry) {
                if (entry->id == id) {
                    return entry;
                }
            }
        }
    }
    for (;;) {
    }
}

PlayerTextures *find_player_textures(int id)
{
    PlayerTextureFile **file, *current;
    PlayerTextures *entry;
    for (file = player_texture_files; (current = *file); ++file) {
        if (current->magic == PTEX) {
            for (entry = current->players; entry->id >= 0; ++entry) {
                if (entry->id == id) {
                    return entry;
                }
            }
        }
    }
    for (;;) {
    }
}
