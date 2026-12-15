#ifndef JGR_EDITOR_VIEWS_H
#define JGR_EDITOR_VIEWS_H

#include "draw/render.h"

typedef struct {
    RenderScreen sizes[3];
} EditorScreens;

/* views of the tag, one for each size, by Editor3D.size. each panel draws
 * through the views its name gives. editor_open_keyboard starts the blend
 * picker at the center of editor_initial_views */
extern EditorScreens editor_initial_views;
extern EditorScreens editor_keyboard_views;
extern EditorScreens editor_blend_views;
extern EditorScreens editor_tools_views;
extern EditorScreens editor_confirm_views;
extern EditorScreens editor_confirm_thumbnails;
extern EditorScreens editor_exit_views;
extern EditorScreens editor_exit_tags;
extern EditorScreens editor_exit_thumbnails;
extern EditorScreens editor_capture_views;

/* views that serve every size. all are full-screen but editor_blend_letter,
 * which centers the selected letter on the blend picker */
extern RenderScreen editor_brush_canvas_screen;
extern RenderScreen editor_brush_preview_screen;
extern RenderScreen editor_brush_overlay_screen;
extern RenderScreen editor_keyboard_screen;
extern RenderScreen editor_blend_screen;
extern RenderScreen editor_blend_letter;
extern RenderScreen editor_tools_screen;
extern RenderScreen editor_confirm_screen;
extern RenderScreen editor_exit_screen;
extern RenderScreen editor_capture_screen;
extern RenderScreen editor_default_screen;

enum { EDITOR_TEXTURE_COUNT = 128 };

typedef struct {
    TextureList *items[EDITOR_TEXTURE_COUNT];
} EditorTextureLists;

/* two copies of one table: letter_textures' lists, by Editor3D.texture_index */
extern EditorTextureLists editor_letter_lists;
extern EditorTextureLists editor_preview_lists;
/* each lens's field of view, in degrees */
extern float editor_camera_degrees[4];

/* the command keys' cells. a wide key spans two or three cells, and is
 * named by its leftmost */
enum {
    KEY_LATIN = 0,
    KEY_KANA = 3,
    KEY_PREV = 6,
    KEY_NEXT = 9,
    KEY_DELETE = 12,
    KEY_BACK = 58,
    KEY_BRUSH = 70,
    KEY_BLEND = 73
};

/* Editor3D.alphabet, the keyboard's grid */
enum { ALPHABET_KANA, ALPHABET_LATIN };
enum { KEY_COLUMNS = 15, KEY_ROWS = 5, KEY_COUNT = KEY_ROWS * KEY_COLUMNS };
extern unsigned editor_kana_keys[KEY_ROWS][KEY_COLUMNS];
extern unsigned editor_latin_keys[][KEY_COLUMNS];
#if defined(JGR_EU) || defined(JGR_JP)
/* each language's Latin grid, by LANGUAGE_*. languages may share a grid */
extern unsigned *editor_language_keys[6];
#endif

/* "XX", which the tool panels copy for each letter. editor_write_glyph writes
 * the letter's code over the copy. a two-byte code keeps the terminator */
extern char editor_tools_glyph[];
/* the texture panel's label, a full-width "NO." and the number */
extern char editor_number_format[];
/* the blend panel's "XX", which it uses as the tool panels use theirs */
extern char editor_blend_glyph[];

#endif
