#include "archives/requests.h"
#include "editor/editor_views.h"

#pragma aligndata8(editor_camera_degrees)
float editor_camera_degrees[4] = {
#include "content/editor_camera_degrees.inc"
};

/* TAG_SCREENS(y) gives each size its canvas's width and height, centered on
 * x = 320 at y. THUMBNAILS are three quarters as large */
#define FULL_SCREEN {500, 640, 480, 320, 240}
#define TAG_SCREENS(y)                                                         \
    {                                                                          \
        {500, 128, 128, 320, y}, {500, 256, 128, 320, y},                      \
        {                                                                      \
            500, 512, 128, 320, y                                              \
        }                                                                      \
    }
#define THUMBNAILS                                                             \
    {{500, 96, 96, 208, 176},                                                  \
     {500, 192, 96, 224, 176},                                                 \
     {500, 384, 96, 224, 176}}

/* letter_textures' lists, by texture index */
#define LIST(n) (&letter_textures[n].list)
#define LISTS(n)                                                               \
    LIST(n), LIST(n + 1), LIST(n + 2), LIST(n + 3), LIST(n + 4), LIST(n + 5),  \
        LIST(n + 6), LIST(n + 7)
#define LETTER_LISTS                                                           \
    {LISTS(0),  LISTS(8),   LISTS(16),  LISTS(24), LISTS(32), LISTS(40),       \
     LISTS(48), LISTS(56),  LISTS(64),  LISTS(72), LISTS(80), LISTS(88),       \
     LISTS(96), LISTS(104), LISTS(112), LISTS(120)}

/* the EU and JP releases place these two after editor_language_keys */
#if !defined(JGR_EU) && !defined(JGR_JP)
EditorScreens editor_initial_views = {TAG_SCREENS(160)};
EditorTextureLists editor_letter_lists = {LETTER_LISTS};
#endif

/* a cell holds its key's Shift JIS code, or an EditorKeyCode marker from
 * editor_keyboard.c */
unsigned editor_kana_keys[KEY_ROWS][KEY_COLUMNS] = {
#include "content/editor_kana_keys.inc"
};

unsigned editor_latin_keys[][KEY_COLUMNS] = {
#include "content/editor_latin_keys.inc"
};

#if defined(JGR_EU) || defined(JGR_JP)
/* Japanese and Italian take English's grid. German, French and Spanish have
 * their own */
unsigned *editor_language_keys[] = {
    editor_latin_keys[0],
    editor_latin_keys[0],
    editor_latin_keys[KEY_ROWS],
    editor_latin_keys[2 * KEY_ROWS],
    editor_latin_keys[3 * KEY_ROWS],
    editor_latin_keys[0],
};

EditorScreens editor_initial_views = {TAG_SCREENS(160)};
EditorTextureLists editor_letter_lists = {LETTER_LISTS};
#endif

EditorTextureLists editor_preview_lists = {LETTER_LISTS};

RenderScreen editor_keyboard_screen = FULL_SCREEN;
EditorScreens editor_keyboard_views = {TAG_SCREENS(160)};

RenderScreen editor_blend_screen = FULL_SCREEN;
RenderScreen editor_blend_letter = {500, 160, 160, 516, 190};
EditorScreens editor_blend_views = {THUMBNAILS};
char editor_blend_glyph[] = "XX";

RenderScreen editor_tools_screen = FULL_SCREEN;
EditorScreens editor_tools_views = {TAG_SCREENS(192)};
char editor_tools_glyph[] = "XX";

RenderScreen editor_confirm_screen = FULL_SCREEN;
EditorScreens editor_confirm_views = {TAG_SCREENS(160)};
EditorScreens editor_confirm_thumbnails = {THUMBNAILS};

RenderScreen editor_exit_screen = FULL_SCREEN;
EditorScreens editor_exit_views = {TAG_SCREENS(192)};
EditorScreens editor_exit_tags = {TAG_SCREENS(160)};
EditorScreens editor_exit_thumbnails = {THUMBNAILS};

RenderScreen editor_capture_screen = FULL_SCREEN;
/* each canvas's width and height at the screen's top left */
EditorScreens editor_capture_views = {{{500, 128, 128, 64, 64},
                                       {500, 256, 128, 128, 64},
                                       {500, 512, 128, 256, 64}}};
RenderScreen editor_default_screen = FULL_SCREEN;

/* the escapes spell a full-width "NO." in Shift JIS */
char editor_number_format[] = "\x82\x6d\x82\x6e\x81\x44%s";
