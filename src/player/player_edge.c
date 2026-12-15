#include "player/contact_tags.h"
#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "player/player.h"
#include "collision/contact.h"
#include "system/member_offset.h"

/* VERTEX(k) is &hit->vertices[k], and COORD(k, axis) is its axis. the
 * original's arm forms vertex k's byte offset as (k * 2 + k) floats. it adds
 * that to the address of vertex 0, or of its axis */
#ifdef NONMATCHING
#define VERTEX(k) (&hit->vertices[k])
#define COORD(k, axis) (hit->vertices[k].axis)
#else
#define VERTEX_BYTES(k) ((((k) << 1) + (unsigned)(k)) * sizeof(float))
#define VERTEX(k)                                                              \
    ((Vec3 *)((char *)hit + VERTEX_BYTES(k) +                                  \
              MEMBER_OFFSET(SegmentHit, vertices)))
#define COORD(k, axis)                                                         \
    (*(float *)((char *)&hit->vertices[0].axis + VERTEX_BYTES(k)))
#endif
#define ABS(x) ((x) < 0 ? -(x) : (x))
/* the cosine of 85 degrees: a corner within 5 degrees of square */
#define SQUARE_CORNER_COSINE 0.087155F

int align_to_hit_edge(short tag, int angle, SegmentHit *hit, Vec3 *position)
{
    Vec3 heading, projection;
    Vec3 first, second;
    Line line;
    Vec3 start, end;
    unsigned a, b, c, d, i, j, k;
    float shortest = 10000.0F;
    float longest = 0;
    float distance, sine;

    if (has_contact_tag((unsigned short)tag, hit_tags_15_20_22_58_60)) {
        /* the line joins the midpoints of the two edges at the square corner */
        for (k = 0; k < 3; ++k) {
            a = k;
            b = (k + 1) % 3;
            d = (k + 2) % 3;
            first.x = COORD(b, x) - hit->vertices[k].x;
            first.y = COORD(b, y) - hit->vertices[k].y;
            first.z = COORD(b, z) - hit->vertices[k].z;
            njUnitVector(&first);
            second.x = COORD(d, x) - hit->vertices[k].x;
            second.y = COORD(d, y) - hit->vertices[k].y;
            second.z = COORD(d, z) - hit->vertices[k].z;
            njUnitVector(&second);
            if (ABS(vector_dot(&first, &second)) < SQUARE_CORNER_COSINE) {
                break;
            }
        }
        if (k < 3) {
            c = a;
        } else {
            /* no corner is square. the original loops forever, and the port
             * takes vertex 0's */
#ifdef NONMATCHING
            a = 0;
            b = 1;
            c = 0;
            d = 2;
#else
            for (;;) {
            }
#endif
        }
    } else {
        /* the line joins the midpoints of the shortest and longest edges */
        /* @bug a and b stay uninitialized when no edge is shorter than 10000,
         * and c and d when none is longer than zero. the port starts all four
         * on the first edge */
#ifdef NONMATCHING
        a = c = 0;
        b = d = 1;
#endif
        for (i = 0; i < 3; ++i) {
            j = (i + 1) % 3;
            distance = vector_distance(VERTEX((int)i), VERTEX(j));
            if (distance < shortest) {
                shortest = distance;
                a = i;
                b = j;
            }
            if (distance > longest) {
                longest = distance;
                c = i;
                d = j;
            }
        }
    }

    start.x = (COORD(a, x) + COORD(b, x)) * 0.5F;
    start.y = (COORD(a, y) + COORD(b, y)) * 0.5F;
    start.z = (COORD(a, z) + COORD(b, z)) * 0.5F;
    end.x = (COORD(c, x) + COORD(d, x)) * 0.5F;
    end.y = (COORD(c, y) + COORD(d, y)) * 0.5F;
    end.z = (COORD(c, z) + COORD(d, z)) * 0.5F;
    line.origin.x = start.x;
    line.origin.y = start.y;
    line.origin.z = start.z;
    line.direction.x = end.x - start.x;
    line.direction.y = end.y - start.y;
    line.direction.z = end.z - start.z;
    njDistanceP2L(&hit->point, &line, position);

    /* the heading's projection onto the line, made level, points the way along
     * it nearer to angle. an angle square to the line turns by
     * -ANGLE_QUARTER_TURN */
    sine = njSin(angle);
    heading.x = -sine;
    heading.y = 0;
    heading.z = -njCos(angle);
    line.origin.x = 0;
    line.origin.y = 0;
    line.origin.z = 0;
    line.direction.y = 0;
    njUnitVector(&line.direction);
    njDistanceP2L(&heading, &line, &projection);
    if (projection.z == 0) {
        if (projection.x < 0) {
            angle = ANGLE_QUARTER_TURN;
        } else if (projection.x > 0) {
            angle = -ANGLE_QUARTER_TURN;
        } else {
            angle += -ANGLE_QUARTER_TURN;
        }
    } else {
        angle = game_angle(-projection.x, -projection.z);
    }
    return angle;
}
