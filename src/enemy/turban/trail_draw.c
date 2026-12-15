/* strips a and b run the length of the trail. each is as wide as one of
 * turban_quad's two diagonals, turned to the camera's yaw */
#pragma opt_propagation off
#pragma opt_common_subs off
#include "draw/sprites.h"
#include "motion/angles.h"
#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "system/member_offset.h"
#include "enemy/turban/turban.h"
#include "stages/draw.h"
#include "task/draw.h"
#include "draw/trail.h"
#include "draw/chunk_light.h"

/* the byte offset of trail[i] from trail[0], i * sizeof(Vec3) */
#define VECTOR_OFFSET(i) ((((i) << 1) + (unsigned)(i)) * sizeof(float))
#define SAMPLE(base, field) ((Vec3 *)((base) + MEMBER_OFFSET(Turban, field)))
#define INTENSITY                                                              \
    (*(float *)((char *)enemy->trail_intensity + intensity_offset))

void draw_turban_trail(Turban *enemy)
{
    char *cursor, *tail;
    int intensity_offset;
    Vec3 *b2, *b3, *a2, *a3;
    int i, j;
    Vec3 corners[4];
    Angles rotation;
    TrailVertex a[4], b[4];
    float red, green, blue;
    unsigned color;
    Vec3 *a1, *b1;
    Vec3 *corner1, *corner2, *corner3;
    Vec3 *head;
    unsigned alpha;

    get_stage_light_color(&red, &green, &blue);
    red *= 255;
    green *= 255;
    blue *= 255;
    color = (unsigned)red;
    color = (color << 8) + green;
    color = (color << 8) + blue;
    color |= 0xff000000;
    a[0].color = b[0].color = a[1].color = b[1].color = a[2].color =
        b[2].color = a[3].color = b[3].color = color;
    a[0].u = b[0].u = 0;
    a[1].u = b[1].u = 0;
    a[2].u = b[2].u = 1;
    a[3].u = b[3].u = 1;
    b[0].v = a[0].v = 0.5F;
    b[1].v = a[1].v = 1;
    b[2].v = a[2].v = 0.5F;
    b[3].v = a[3].v = 1;

    aim_toward_vector(&rotation, &current_camera.direction, ANGLE_HALF_TURN);
    njPushMatrixEx();
    njUnitMatrix(0);
    rotate_y(rotation.y);
    transform_points(turban_quad, corners, 4);
    njPopMatrixEx();
    njPushMatrixEx();
    njControl3D(0);
    njSetTexture(enemy->textures);
    njSetTextureNum(1);
    njTextureClampMode(2);

    head = &enemy->trail[0];
    njMemCopy(&a[0].position, head, sizeof(Vec3));
    njMemCopy((a1 = &a[1].position), (head = &enemy->trail[0]), sizeof(Vec3));
    njMemCopy(&b[0].position, (head = &enemy->trail[0]), sizeof(Vec3));
    njMemCopy((b1 = &b[1].position), (head = &enemy->trail[0]), sizeof(Vec3));
    njAddVector(&a[0].position, &corners[0]);
    njAddVector(a1, (corner1 = &corners[1]));
    njAddVector(&b[0].position, (corner2 = &corners[2]));
    njAddVector(b1, (corner3 = &corners[3]));
    njDrawTexture3DExStart(0);
    i = 1;
    cursor = (char *)enemy + VECTOR_OFFSET(i);
    a2 = &a[2].position;
    a3 = &a[3].position;
    b2 = &b[2].position;
    b3 = &b[3].position;
    for (; i < enemy->trail_length; ++i, cursor += sizeof(Vec3)) {
        Vec3 *source = SAMPLE(cursor, trail);
        njMemCopy(a2, source, sizeof(Vec3));
        njMemCopy(a3, source, sizeof(Vec3));
        njMemCopy(b2, source, sizeof(Vec3));
        njMemCopy(b3, source, sizeof(Vec3));
        njAddVector(a2, &corners[0]);
        njAddVector(a3, corner1);
        njAddVector(b2, corner2);
        njAddVector(b3, corner3);
        njDrawTexture3DExSetData(a, 4);
        njDrawTexture3DExSetData(b, 4);
        njMemCopy(&a[0].position, a2, sizeof(Vec3));
        njMemCopy(a1, a3, sizeof(Vec3));
        njMemCopy(&b[0].position, b2, sizeof(Vec3));
        njMemCopy(b1, b3, sizeof(Vec3));
    }
    njDrawTexture3DExEnd();

    /* a translucent strip spans each sample's last step, from previous_trail
     * to trail. its alpha is 255 times trail_intensity squared */
    njMemCopy(&a[0].position, &enemy->previous_trail[0], sizeof(Vec3));
    njMemCopy(a1, &enemy->trail[0], sizeof(Vec3));
    a[0].v = 0;
    a[1].v = 0.5F;
    a[2].v = 0;
    a[3].v = 0.5F;
    a[0].color &= 0xffffff;
    a[1].color &= 0xffffff;
    njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ONE);
    njDrawTexture3DExStart(1);
    j = 1;
    tail = (char *)enemy + VECTOR_OFFSET(j);
    intensity_offset = sizeof(float);
    for (; j < enemy->trail_length;
         tail += sizeof(Vec3), intensity_offset += sizeof(float), ++j) {
        njMemCopy(a2, SAMPLE(tail, previous_trail), sizeof(Vec3));
        njMemCopy(a3, SAMPLE(tail, trail), sizeof(Vec3));
        alpha = (unsigned)(int)(INTENSITY * 255 * INTENSITY) << 24;
        a[2].color = (a[2].color & 0xffffff) | alpha;
        a[3].color = a[2].color;
        njDrawTexture3DExSetData(a, 4);
        njMemCopy(&a[0].position, a2, sizeof(Vec3));
        njMemCopy(a1, a3, sizeof(Vec3));
        a[0].color = a[2].color;
        a[1].color = a[3].color;
    }
    njDrawTexture3DExEnd();
    njPopMatrixEx();
}
