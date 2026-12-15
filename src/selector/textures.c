#include "system/display.h"
#include "selector.h"
#include "assets.h"
#include "task/pool.h"
#include "draw/texture_buffer.h"

void load_selector_textures(void)
{
    void *buffer = syMalloc(LOADING_TEXTURE_BYTES);

    njInitTextureBuffer(buffer, LOADING_TEXTURE_BYTES);
    if (selector_state == START_TEST) {
        njLoadTexture(test_textures);
    } else {
        njLoadTexture(menu_textures);
        njLoadTexture(language_textures[selector_language]);
    }
    syFree(buffer);
}
