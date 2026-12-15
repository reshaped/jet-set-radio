#include "archives/buffers.h"
#include "save/scene.h"
#include "editor/editor_save.h"
#include "task/pool.h"
#include "save/backup.h"

void editor_store_graffiti(EditorSave *save)
{
    GraffitiSizes ids = graffiti_size_ids;
    int blocks = save->bytes >> VMU_BLOCK_SHIFT;
    unsigned char *image;

    if (save->bytes & (VMU_BLOCK - 1)) {
        ++blocks;
    }
    image = syMalloc(blocks << VMU_BLOCK_SHIFT);
#ifdef NONMATCHING
    if (!image) {
        return;
    }
#endif
    clear_bytes(image, blocks << VMU_BLOCK_SHIFT);
    njMemCopy(image, demo_buffer, save->bytes);
    set_graffiti(ids.values[save->size], image, blocks);
    save->dialog = create_save_dialog(&save->task, MODE_SAVE);
}
