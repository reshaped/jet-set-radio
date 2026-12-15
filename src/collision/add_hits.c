#include "collision/query.h"

/* a hit goes after every hit of its distance, so ties keep their order */
static inline void insert_hit(Hit **head, Hit *hit)
{
    Hit *current, *next;
    current = *head;
    if (current) {
        if (current->distance > hit->distance) {
            *head = hit;
            hit->next = current;
        } else {
            for (;;) {
                next = current->next;
                if (next) {
                    if (next->distance > hit->distance) {
                        current->next = hit;
                        hit->next = next;
                        break;
                    }
                } else {
                    current->next = hit;
                    hit->next = 0;
                    break;
                }
                current = next;
            }
        }
    } else {
        *head = hit;
        hit->next = 0;
    }
}

void add_hits(int type, float distance, void *query_data, void *collision_data)
{
    Hit *collision_hit, *query_hit;
#ifdef NONMATCHING
    /* the port's alloc_hits can return null, so the port takes both hits
     * before linking either. when query_hit fails, collision_hit goes back to
     * the pool */
    {
        unsigned saved_block = hits_block;
        unsigned saved_count = hits_count;
        collision_hit = collision_hits ? alloc_hits() : 0;
        if (collision_hits && !collision_hit) {
            return;
        }
        query_hit = query_hits ? alloc_hits() : 0;
        if (query_hits && !query_hit) {
            hits_block = saved_block;
            hits_count = saved_count;
            return;
        }
    }
#endif
    if (collision_hits) {
#ifndef NONMATCHING
        collision_hit = alloc_hits();
#endif
        collision_hit->tag = query_tag;
        collision_hit->id = query_id;
        collision_hit->distance = distance;
        collision_hit->type = type;
        collision_hit->data = collision_data;
        insert_hit(collision_hits, collision_hit);
    }
    if (query_hits) {
#ifndef NONMATCHING
        query_hit = alloc_hits();
#endif
        query_hit->tag = collision_tag;
        query_hit->id = collision_id;
        query_hit->distance = distance;
        query_hit->type = type;
        query_hit->data = query_data;
        insert_hit(query_hits, query_hit);
    }
}
