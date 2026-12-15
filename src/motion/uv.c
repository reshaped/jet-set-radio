/* texture scrolling: a UvAnimation's tracks shift the texture coordinates of
 * a model's strips, in place */
#include "runtime.h"
#include "motion/uv.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* the polygon chunk types shift_mesh_uv knows, beside mesh.h's CHUNK_TEXTURE
 * and CHUNK_END. a material chunk's type is CHUNK_MATERIAL with a bit for
 * each color it holds */
enum {
    CHUNK_NULL = 0,
    CHUNK_BLEND = 1,
    CHUNK_MIPMAP = 2,
    CHUNK_SPECULAR = 3,
    CHUNK_MATERIAL = 16,
    MATERIAL_DIFFUSE = 1,
    MATERIAL_AMBIENT = 2,
    MATERIAL_SPECULAR = 4,
    CHUNK_STRIP = 64,
    CHUNK_STRIP_UV = 65,
    CHUNK_STRIP_UV_COLOR = 71,
    TEXTURE_ID_MASK = 0x3fff,
    STRIP_COUNT_MASK = 0x3fff
};

void update_uv_animation(Model *model, UvAnimation *animation)
{
    int time, i, j;
#ifdef NONMATCHING
    /* the stages call this from their draws, which the port can run at a
     * tick's midpoint too. only the tick's own draw advances the tracks */
    if (port_is_midpoint()) {
        return;
    }
#endif
    int count = animation->count;

    for (i = 0; i < count; ++i) {
        UvTrack *track = &animation->tracks[i];
        time = 0;
        for (j = 0; j < track->count; ++j) {
            UvStep *step = &track->steps[j];
            time += step->duration;
            if (time == track->timer) {
                shift_object_uv(model, (int)step->u, (int)step->v,
                                track->texture);
            }
        }
#ifdef NONMATCHING
        if (++track->timer > time) {
#else
        if (++track->timer > uv_track_duration(track)) {
#endif
            track->timer = 0;
        }
    }
}

int shift_object_uv(Model *model, int u, int v, int texture)
{
    return shift_model_uv(model, u, v, texture);
}

int shift_model_uv(Model *model, int u, int v, int texture)
{
    if (!model) {
        return 0;
    }
    do {
        shift_mesh_uv(model->mesh, u, v, texture);
        if (model->child) {
            shift_model_uv(model->child, u, v, texture);
        }
        model = model->sibling;
    } while (model);
    return 1;
}

/* a texture chunk whose number is texture turns scrolling on for the strips
 * after it. one of another number turns it off. a vertex of a UV strip is its
 * index, then u and v. a strip's length is negative for the other winding */
int shift_mesh_uv(Mesh *mesh, int u, int v, int texture)
{
    short *p;
    int active = 0, strips, vertices, type;

    if (!mesh) {
        return 0;
    }
    p = (short *)mesh->polygons;
    while ((type = *p & CHUNK_TYPE_MASK) != CHUNK_END) {
        switch (type) {
        case CHUNK_NULL:
        case CHUNK_BLEND:
        case CHUNK_MIPMAP:
        case CHUNK_SPECULAR:
            ++p;
            break;
        case CHUNK_TEXTURE:
            ++p;
            if ((*p++ & TEXTURE_ID_MASK) == texture) {
                active = 1;
            } else {
                active = 0;
            }
            break;
        case CHUNK_MATERIAL | MATERIAL_DIFFUSE:
        case CHUNK_MATERIAL | MATERIAL_AMBIENT:
        case CHUNK_MATERIAL | MATERIAL_DIFFUSE | MATERIAL_AMBIENT:
        case CHUNK_MATERIAL | MATERIAL_SPECULAR:
        case CHUNK_MATERIAL | MATERIAL_DIFFUSE | MATERIAL_SPECULAR:
        case CHUNK_MATERIAL | MATERIAL_AMBIENT | MATERIAL_SPECULAR:
        case CHUNK_MATERIAL | MATERIAL_DIFFUSE | MATERIAL_AMBIENT |
            MATERIAL_SPECULAR:
        case CHUNK_STRIP: {
            int length = p[1];
            ++p;
            p += length + 1;
            break;
        }
        case CHUNK_STRIP_UV:
        case CHUNK_STRIP_UV_COLOR:
            p += 2;
            strips = *p++ & STRIP_COUNT_MASK;
            while (strips--) {
                vertices = (int)fabsf((float)*p++);
                while (vertices--) {
                    ++p;
                    if (active) {
                        *p++ += u;
                        *p++ += v;
                    } else {
                        p += 2;
                    }
                }
            }
            break;
        default:
            for (;;) {
            }
        }
    }
    return 1;
}

/* the steps' total duration, summed as the original sums it. it adds two steps
 * a pass until at most two are left, then one at a time */
#pragma opt_strength_reduction off
#pragma opt_propagation off
int uv_track_duration(UvTrack *track)
{
    int i, time;
    int limit;
    unsigned offset, step;
    UvStep *steps, *pair;
    int first, count;

    count = track->count;
    time = 0;
    i = 0;
    if (count > 0) {
        limit = count - 2;
        if (count > 2) {
            steps = track->steps;
            step = 0;
            do {
                pair = (UvStep *)((char *)steps + step);
                first = pair->duration + time;
                ++pair;
                time = pair->duration + first;
                i += 2;
                step += 2 * sizeof(UvStep);
            } while (i < limit);
        }
        goto tail;
    next:
        time += ((UvStep *)((char *)track->steps + offset))->duration;
        ++i;
        offset += sizeof(UvStep);
    check:
        if (i < count) {
            goto next;
        }
    }
    return time;

tail:
    offset = i * sizeof(UvStep);
    goto check;
}
