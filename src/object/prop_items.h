#ifndef JGR_PROP_ITEMS_H
#define JGR_PROP_ITEMS_H

#include "draw/material.h"
#include "stages/reactive_prop.h"
#include "stages/resources.h"
#include "motion/mesh.h"
#include "collision/body_model.h"

enum PropItemState {
    PROP_ITEM_START,
    PROP_ITEM_MOVE,
    PROP_ITEM_STOP,
    PROP_ITEM_REMOVE
};

enum PropGroupState {
    PROP_GROUP_START,
    PROP_GROUP_ACTIVE,
    PROP_GROUP_WAIT_CHILDREN,
    PROP_GROUP_REMOVE
};

typedef struct {
    Task task;
    int state;
    unsigned ticks;
    Vec3 reserved_position;
    Vec3 position;
} PropItems;

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    Model *model;
    int reserved_model[2];
    TextureList *textures;
    unsigned char *texture_byte;
    Sphere *sphere;
    Hit *sphere_hits;
    CollisionBody *body;
    Hit *body_hits;
    unsigned ticks;
    Task *owner;
    Task *group;
    int owner_id;
    unsigned roll, yaw; /* degrees, which turn the sphere about the item */
    SoundEffect *sound;
    int reserved_sound, unused_flag;
} PropItem;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    unsigned char *texture_byte;
    unsigned ticks;
} PropItemCommand;

void init_prop_items(Task *task, void *arg);
void destroy_prop_items(Task *task);
void update_prop_items(Task *task);
/* an item at x, y, z in group, a task from create_prop_items. null when no
 * task ID is free */
Task *create_prop_item(Task *group, float x, float y, float z);
void stop_prop_item(Task *task);
void init_prop_item(Task *task, void *arg);
void destroy_prop_item(Task *task);
void update_prop_item(Task *task);
void draw_prop_item(Task *task);
void prepare_prop_item(Task *task);
void init_prop_item_command(Task *task, Command *entry);
void destroy_prop_item_command(Command *entry);
void draw_prop_item_command(Command *entry);

#define GROUP(task) ((PropItems *)(task))
#define ITEM(task) ((PropItem *)(task))

/* a group of items under parent at x, y, z, where parent is the prop that
 * releases them. null when no task ID is free. the group starts with one
 * item. an item whose sphere touches the prop starts another item at the
 * point of contact. each item checks for that every 5 ticks, or 4 in PAL50.
 * the group stops its items after 4 seconds, and deletes itself once they
 * are gone */
Task *create_prop_items(Task *parent, float x, float y, float z);
Task *create_prop_effect(Task *parent, float x, float y, float z);

/* the sphere's center from an item's position, before yaw and roll turn it */
extern Vec3 prop_item_offset;

/* the collision model of each item's body, which update_prop_item places at
 * the center of the item's sphere */
extern CollisionModel prop_item_model;

extern NinjaMaterial prop_effect_material, prop_command_material;

#endif
