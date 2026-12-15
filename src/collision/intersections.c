#include "collision/contact.h"

int segment_plane(Vec3 *start, Vec3 *end, Plane *plane, Vec3 *point)
{
    Line line;
    Vec3 b, a;

    make_line(&line, start, end);
    if (DEGENERATE(line)) {
        return 0;
    }
    if (njDistanceL2PL(&line, plane, point) != 0) {
        return 0;
    }
    difference(&a, point, start);
    difference(&b, point, end);
    if (vector_dot(&a, &b) > 0) {
        return 0;
    }
    return 1;
}

int point_near_segment(Vec3 *point, Vec3 *start, Vec3 *end, float radius,
                       float *distance)
{
    Line line;
    Vec3 b, a, projection;

    make_line(&line, start, end);
    if (DEGENERATE(line)) {
        return 0;
    }
    *distance = njDistanceP2L(point, &line, &projection);
    if (*distance > radius) {
        return 0;
    }
    difference(&a, &projection, start);
    difference(&b, &projection, end);
    if (vector_dot(&a, &b) > 0) {
        return 0;
    }
    return 1;
}

int segments_near(Vec3 *start, Vec3 *end, Vec3 *other_start, Vec3 *other_end,
                  float radius, float *distance)
{
    Line line, other;
    Vec3 b, a, first, second;
    Vec3 *end_offset;

    make_line(&line, start, end);
    make_line(&other, other_start, other_end);
    if (DEGENERATE(line)) {
        return 0;
    }
    if (DEGENERATE(other)) {
        return 0;
    }
    *distance = njDistanceL2L(&line, &other, &first, &second);
    if (*distance > radius) {
        return 0;
    }
    difference(&a, &first, start);
    difference(&b, &first, end);
    end_offset = &b;
    if (vector_dot(&a, end_offset) > 0) {
        return 0;
    }
    difference(&a, &second, other_start);
    difference(&b, &second, other_end);
    if (vector_dot(&a, end_offset) > 0) {
        return 0;
    }
    return 1;
}
