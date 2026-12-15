#ifndef JGR_TEXTURES_TEXTURE_H
#define JGR_TEXTURES_TEXTURE_H

/* Ninja's NJS_TEXNAME, field for field. njSetTextureName and njLoadTexture
 * both write it, so a list's names can't be const */
typedef struct {
    /* a file name, or a TextureInfo where attributes has TEXTURE_MEMORY */
    void *filename;
    unsigned attributes;
    /* the global index, until njLoadTexture puts the address of the
     * texture's memory record here */
    unsigned address;
} TextureName;

/* Ninja's NJS_TEXLIST. njLoadTexture loads the first count names */
typedef struct {
    TextureName *textures;
    unsigned count;
} TextureList;

/* make list current: a material's texture number selects one of its names.
 * it returns 1, or -1 for a null list. a null list leaves the current list
 * as it was */
int njSetTexture(TextureList *list);

/* a list and the images its names load from. process_transition binds name
 * i to images[i] for each i below list->count, then loads the list. a null
 * list ends a table of bindings */
typedef struct {
    TextureList *list;
    void **images;
} TextureBinding;

#endif
