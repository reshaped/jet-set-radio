#include <assert.h>
#include <stddef.h>
#include "collision/model.h"
#include "player/player_assets.h"
#include "stages/stage_targets.h"

unsigned char demo_buffer[PLAYER_MODEL_OFFSET + sizeof(PlayerFile)];
unsigned char enemy_buffer[PLAYER_MODEL_OFFSET + sizeof(PlayerFile)];

typedef struct {
    PlayerFile file;
    PlayerResource resources[3];
    PlayerAssets players[2];
    CollisionModel root, child, sibling;
    Geometry geometry;
    Vec3 vertices[3];
    Face face;
    short indices[3];
    Attachments attachments;
    Attachment marker;
    StageObject target;
    TargetPoint point;
    TargetVolume volume;
    Model model;
    Mesh mesh;
    TargetPaint paint, branch, next;
    unsigned color;
    Motion *extra[PLAYER_EXTRA_MOTION_COUNT];
    KeyAsset *keys[2];
    KeyAsset key;
    KeyMotion motion;
    struct {
        void *keys[2];
        unsigned counts[2];
    } tracks[2];
} Archive;

/* OFFSET is a field's offset in the image. ADDRESS is its address in the
 * image as packed at OLD_BASE */
#define OLD_BASE 0x1000
#define OFFSET(field) ((void *)offsetof(Archive, field))
#define ADDRESS(field) ((void *)(OLD_BASE + offsetof(Archive, field)))

static void truncated_player(void)
{
    Archive a = {0};
    const PlayerFile header = {PLAY, OFFSET(resources), OFFSET(players)};
    int end = offsetof(Archive, players) + sizeof(a.players[0].id);

    /* the member ends just past the first skater's ID, so the port refuses
     * it. that skater's model slots lie past that end, in sector padding */
    a.file = header;
    a.players[0].models[0][0] = OFFSET(model);
    relocate_player(&a.file, end);
    assert(!a.file.magic && a.file.players == header.players);
    assert(a.players[0].models[0][0] == OFFSET(model));

    /* a negative first ID ends the skater table within the member, so the
     * port relocates it */
    a.file = header;
    a.players[0].id = -1;
    relocate_player(&a.file, end);
    assert(a.file.magic == PLAY && a.file.players == a.players);

    a.file = header;
    relocate_player(&a.file, end - 1);
    assert(!a.file.magic);

    a.file = header;
    a.file.resources = (void *)-1;
    relocate_player(&a.file, sizeof(a));
    assert(!a.file.magic);

    a.file = header;
    a.resources[0].type = PLAYER_PRIMARY_MODEL;
    a.resources[0].ref.model = OFFSET(model);
    relocate_player(&a.file, offsetof(Archive, resources[0].ref));
    assert(!a.file.magic && a.resources[0].ref.model == OFFSET(model));

    a.file = header;
    relocate_player(&a.file, offsetof(Archive, model) + sizeof(Model) - 1);
    assert(!a.file.magic && a.resources[0].ref.model == OFFSET(model));

    a.file = header;
    a.resources[1].type = PLAYER_SECONDARY_MOTIONS;
    a.resources[1].ref.motions = OFFSET(extra);
    a.extra[0] = (Motion *)sizeof(a);
    relocate_player(&a.file, sizeof(a));
    assert(!a.file.magic && a.resources[0].ref.model == OFFSET(model));

    a.file = header;
    a.resources[1].type = PLAYER_KEY_LIST;
    a.resources[1].ref.keys = OFFSET(keys);
    a.keys[0] = OFFSET(key);
    a.key.motion = OFFSET(motion);
    relocate_player(&a.file, offsetof(Archive, motion) + sizeof(KeyMotion) - 1);
    assert(!a.file.magic && a.resources[0].ref.model == OFFSET(model));
}

static void collision_tree(void)
{
    Archive a = {0};
    a.file = (PlayerFile){PLAY, OFFSET(resources), OFFSET(players)};
    a.players[0].id = -1;
    a.resources[0].type = PLAYER_COLLISION_TREE;
    a.resources[0].ref.collision = OFFSET(root);
    a.root.child = OFFSET(child);
    a.child.sibling = OFFSET(sibling);
    a.child.type = COLLISION_MESH;
    a.child.shape = OFFSET(geometry);
    a.geometry = (Geometry){OFFSET(vertices), OFFSET(face), 3, 1};
    a.face.indices = OFFSET(indices);
    a.sibling.attachments = OFFSET(attachments);
    a.attachments.points = OFFSET(marker);
    relocate_player(&a.file, sizeof(a));
    assert(a.file.resources == a.resources && a.file.players == a.players);
    assert(a.resources[0].ref.collision == &a.root);
    assert(a.root.child == &a.child && a.child.sibling == &a.sibling);
    assert(a.child.shape == &a.geometry && a.geometry.vertices == a.vertices);
    assert(a.geometry.faces == &a.face && a.face.indices == a.indices);
    assert(a.sibling.attachments == &a.attachments);
    assert(a.attachments.points == &a.marker);

    a.file = (PlayerFile){PLAY, OFFSET(resources), OFFSET(players)};
    a.resources[0].type = PLAYER_PRIMARY_MOTIONS;
    a.resources[0].ref.motions = OFFSET(tracks);
    relocate_player(&a.file, sizeof(a));
    assert(a.file.magic == 0);
}

static void target_and_motion(void)
{
    Archive a = {0};
    StageObject *target = ADDRESS(target);
    KeyMotion *motion = ADDRESS(motion);
    Model child = {0};
    a.target.points = ADDRESS(point);
    a.target.volumes = ADDRESS(volume);
    a.target.model = ADDRESS(model);
    a.target.paint = ADDRESS(paint);
    a.model.mesh = OFFSET(mesh);
    a.mesh.vertices = OFFSET(indices);
    a.paint.child = OFFSET(branch);
    a.branch.sibling = OFFSET(next);
    a.next.vertices = OFFSET(color);
    relocate_target_ref(&target, OLD_BASE, (AssetAddress)&a);
    assert(target == &a.target && target->points == &a.point);
    assert(target->volumes == &a.volume && target->model == &a.model);
    assert(a.model.mesh == &a.mesh && a.mesh.vertices == (void *)a.indices);
    assert(target->paint == &a.paint && a.paint.child == &a.branch);
    assert(a.branch.sibling == &a.next && a.next.vertices == &a.color);
    target = (StageObject *)-1;
    relocate_target_ref(&target, OLD_BASE, (AssetAddress)&a);
    assert(target == (StageObject *)-1);

    a.model.child = &child;
    /* interpolation's low nibble gives 2 channels, as many key arrays as each
     * of Archive's tracks holds. relocate_keys masks off the high nibble */
    a.motion.interpolation = 0x12;
    a.motion.tracks = OFFSET(tracks);
    a.tracks[0].keys[1] = OFFSET(vertices);
    a.tracks[1].keys[0] = OFFSET(color);
    a.tracks[1].counts[0] = 1;
    relocate_keys(&a.model, &motion, OLD_BASE, (AssetAddress)&a);
    assert(motion == &a.motion && motion->tracks == a.tracks);
    assert(!a.tracks[0].keys[0] && a.tracks[0].keys[1] == a.vertices);
    assert(a.tracks[1].keys[0] == &a.color && a.tracks[1].counts[0] == 1);
}

typedef struct {
    PlayerTextureFile file;
    TextureResource resources[2];
    PlayerTextures players[2];
    TextureList list;
    TextureName names[5];
    void *images[5];
    unsigned pixels[5];
} Textures;

#define TEX(field) ((void *)offsetof(Textures, field))

static void textures(unsigned count)
{
    Textures t = {0};
    t.file = (PlayerTextureFile){PTEX, TEX(resources), TEX(players)};
    t.resources[0] = (TextureResource){TEX(list), TEX(images)};
    t.list = (TextureList){TEX(names), count};
    for (unsigned i = 0; i < count; ++i) {
        t.images[i] = TEX(pixels[i]);
    }
    t.players[1].id = -1;
    for (unsigned set = 0; set < PLAYER_ASSET_SETS - 1; ++set) {
        for (unsigned i = 0; i < PLAYER_SET_SIZE; ++i) {
            t.players[0].textures[set][i] = TEX(list);
        }
    }
    assert(relocate_player_textures(&t.file) == t.resources);
    assert(t.resources[0].list == &t.list && t.list.textures == t.names);
    assert(t.resources[0].images == t.images);
    for (unsigned i = 0; i < count; ++i) {
        assert(t.images[i] == &t.pixels[i]);
    }
    assert(t.file.players == t.players);
    assert(t.players[0].textures[4][3] == &t.list);
    assert(!t.players[0].textures[5][0]);
}

int main(void)
{
    Textures incomplete = {0};
    incomplete.file = (PlayerTextureFile){PTEX, TEX(resources), TEX(players)};
    assert(!relocate_player_textures(&incomplete.file));
    assert(!incomplete.file.magic);
    truncated_player();
    collision_tree();
    target_and_motion();
    for (unsigned count = 0; count <= 5; ++count) {
        textures(count);
    }
    return 0;
}
