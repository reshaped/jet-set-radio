#include <assert.h>
#include "enemy/denki/denki.h"
#include "motion/shadow.h"
#include "motion/enemy_view.h"

#define ROTATED_NAMES 9
#define SPARE_NAME 9

static Denki enemy;
static EnemyTask owner;
static Model models[7];
static Motion motions[2];
static TextureList textures[2];
static TextureList *current;
static int visibility, fades, depth, shadows, bodies, details, parts, angle;
static int midpoint;

#ifdef NONMATCHING
int port_is_midpoint(void)
{
    return midpoint;
}
#endif

DenkiTiming denki_timing = {10, 30, 0, 0, 0};
BoundingSphere denki_bounds;
Model *denki_part_models[3] = {&models[3], &models[4], &models[5]};
Model *denki_detail_model = &models[6];
Motion *denki_detail_motion = &motions[1];
TextureList *denki_detail_texture = &textures[1];
int enemy_shadow_angle = 45;

int set_enemy_fade(BoundingSphere *sphere, float near_range, float far_range)
{
    assert(sphere == &denki_bounds && near_range == 10 && far_range == 30);
    ++fades;
    return visibility;
}

int njSetTexture(TextureList *list)
{
    current = list;
    return 0;
}

void set_mesh_rotation(int rotation)
{
    /* 35 is enemy_shadow_angle, 45, less the owner's yaw of 10 */
    assert(rotation == 35);
}

int njPushMatrixEx(void)
{
    ++depth;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth > 0);
    --depth;
    return 1;
}

void translate(float x, float y, float z)
{
    assert(depth == 1 && x == 2 && y == 0 && z == 5);
}

void rotate_y(int rotation)
{
    angle = rotation;
}

void njCnkEasyDrawObject(Model *model)
{
    int i = parts ? 2 : 0;
    assert(depth == 2 && current == &enemy.parts);
    assert(model == denki_part_models[i] && angle == 100 + i);
    ++parts;
}

void njTranslateEx(Vec3 *point)
{
    assert(depth == 1 && details < 2);
    assert(point == &enemy.detail_points[details]);
}

void scale_matrix(float x, float y, float z)
{
    assert(depth == 1 && x == 3 && y == 3 && z == 3);
}

int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    if (model == denki_detail_model) {
        assert(current == denki_detail_texture &&
               motion == denki_detail_motion);
        assert(depth == 1 && frame == 7 && mode == MESH_EASY);
        ++details;
    } else {
        assert(!depth && motion == enemy.motion && frame == 8);
        if (model == enemy.shadow) {
            assert(mode == MESH_ROTATED && visibility == ENEMY_FULL_DETAIL &&
                   !bodies);
            ++shadows;
        } else {
            assert(current == enemy.textures);
            assert(model == (visibility == ENEMY_FULL_DETAIL
                                 ? enemy.model
                                 : enemy.lod_model));
            assert(mode ==
                   (visibility == ENEMY_FULL_DETAIL ? MESH_TOON : MESH_EASY));
            ++bodies;
        }
    }
    return 0;
}

static void check_draw(int visible, unsigned flags, int state)
{
    unsigned i;
    int active = !(flags & (ENEMY_DEPARTED | ENEMY_HIDDEN));
    owner.flags = flags;
    visibility = visible;
    enemy.state = state;
    current = 0;
    fades = shadows = bodies = details = parts = 0;
    for (i = 0; i < DENKI_PART_TEXTURES; ++i) {
        enemy.names[i] = (TextureName){&enemy.names[i], i + 10, 100 + i};
    }

    draw_denki(&enemy.task);
    assert(!depth && fades == !(flags & ENEMY_DEPARTED));
    if (!(flags & ENEMY_DEPARTED)) {
        flags = visible ? flags & ~DENKI_CULLED : flags | DENKI_CULLED;
    }
    assert(owner.flags == flags);
    assert(shadows == (active && visible == 1));
    assert(bodies == (active && visible));
    assert(parts == (active ? 2 : 0));
    assert(details == (active && state != DENKI_COOLDOWN ? 2 : 0));
    /* an active final draw rotates the first nine names down by one. the spare
     * tenth name keeps a copy of the old first */
    for (i = 0; i < DENKI_PART_TEXTURES; ++i) {
        unsigned from = active && !midpoint
                            ? (i == SPARE_NAME ? 0 : (i + 1) % ROTATED_NAMES)
                            : i;
        assert(enemy.names[i].filename == &enemy.names[from]);
        assert(enemy.names[i].attributes == from + 10);
        assert(enemy.names[i].address == 100 + from);
    }
}

int main(void)
{
    enemy.owner = &owner;
    owner.rotation.y = 10;
    enemy.model = &models[0];
    enemy.lod_model = &models[1];
    enemy.shadow = &models[2];
    enemy.textures = &textures[0];
    enemy.motion = &motions[0];
    enemy.frame = 8;
    enemy.detail_frame = 7;
    enemy.detail_scale = 3;
    enemy.joint1 = (Vec3){2, 4, 5};
    enemy.part_timers[0] = 1;
    enemy.part_timers[1] = -1;
    enemy.part_timers[2] = 2;
    enemy.part_yaws[0] = 100;
    enemy.part_yaws[2] = 102;
    check_draw(ENEMY_FULL_DETAIL, ENEMY_DEPARTED, DENKI_START);
    check_draw(ENEMY_CULLED, ENEMY_HIDDEN, DENKI_START);
    check_draw(ENEMY_CULLED, 0, DENKI_START);
    check_draw(ENEMY_FULL_DETAIL, DENKI_CULLED, DENKI_START);
    check_draw(ENEMY_LOW_DETAIL, 0, DENKI_COOLDOWN);
#ifdef NONMATCHING
    midpoint = 1;
    check_draw(ENEMY_FULL_DETAIL, 0, DENKI_START);
#endif
    return 0;
}
