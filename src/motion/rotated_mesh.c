#include "motion/vector.h"
#pragma opt_common_subs off
#include "ninja_memory.h"
#include "motion/shadow.h"
#include "draw/matrix.h"

Vec3 mesh_origin = {0, 0, 0};

void draw_rotated_mesh(Mesh *mesh)
{
    Mesh copy;
    Vec3 origin, point;
    int *buffer;
    int *vertices;
    int end;
    int count;
    int i;

    buffer = SHADOW_VERTICES;
    copy = *mesh;
    njPushMatrixEx();
    njRotateY(0, mesh_rotation);
    vertices = mesh->vertices;
    copy.vertices = SHADOW_VERTICES;
    count = vertices[1] >> VERTEX_COUNT_SHIFT;
    end = ((count << 1) + (unsigned)count) + VERTEX_HEADER_WORDS;
    njMemCopy4(buffer, vertices, VERTEX_HEADER_WORDS);
    njCalcPoints(0, (Vec3 *)(vertices + VERTEX_HEADER_WORDS),
                 (Vec3 *)(buffer + VERTEX_HEADER_WORDS), count);
    SHADOW_VERTICES[end++] = CHUNK_END;
    /* end already counts the CHUNK_END. the scan therefore also tests the word
     * after the source's last vertex, which must not be 0 */
    for (i = VERTEX_HEADER_WORDS; i < end; i += sizeof(Vec3) / 4) {
        if (!vertices[i]) {
            origin = mesh_origin;
            njCalcPoint(0, &origin, &point);
            point.x += light_vector.x * shadow_projection_scale.x;
            point.y += light_vector.y * shadow_projection_scale.y;
            point.z += light_vector.z * shadow_projection_scale.z;
            njMemCopy4(buffer + i, &point, sizeof(Vec3) / 4);
            break;
        }
    }
    njUnitMatrix(0);
    njCnkModDrawModel(&copy);
    njPopMatrixEx();
}

void draw_rotated_object(Model *model)
{
    while (model) {
        njPushMatrixEx();
        if (!(model->flags & MODEL_UNIT_POSITION)) {
            njTranslateEx(&model->position);
        }
        if (!(model->flags & MODEL_UNIT_ROTATION)) {
            njRotateEx(&model->rotation, 0);
        }
        if (!(model->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&model->scale);
        }
        if (model->mesh) {
            draw_rotated_mesh(model->mesh);
        }
        if (model->child) {
            draw_rotated_object(model->child);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
