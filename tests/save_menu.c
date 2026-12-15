#include <assert.h>
#include <string.h>
#include "save/menu_input.h"

SaveWork save_work;
GameSettings game_settings;
SaveNames save_names = {.files = {[SAVE_VM] = "JETGRIND__VM"}};
SaveFile system_files[2], small_files[2], large_files[2], xlarge_files[2];
unsigned char vmu_program[30 * VMU_BLOCK];

static Card card = {.mounted = 1};
static int ready = 1, busy, free_blocks, file_bytes, lcd, error;
static int defrags, saves, programs, attributes, frees;
static void *last_freed;
static const char *existing;
static unsigned char workspace[VMU_BLOCK], image[4 * VMU_BLOCK];

int selected_drive(SaveTask *save)
{
    return 1;
}
Card *get_card(int drive)
{
    assert(drive == 1);
    return &card;
}
int buIsReady(int drive)
{
    return ready;
}
int buStat(int drive)
{
    return busy;
}
int buGetLastError(int drive)
{
    return error;
}
int buGetDiskFree(int drive, int type)
{
    assert(!type);
    return free_blocks;
}
int save_file_size(SaveFile *file)
{
    assert(file == system_files);
    return file_bytes;
}
void set_lcd_mode(int mode)
{
    lcd = mode;
}

int buFindExecFile(int drive, char *name)
{
    assert(drive == 1);
    if (!existing) {
        return -251;
    }
    strcpy(name, existing);
    return 0;
}

void *syMalloc(unsigned bytes)
{
    assert(bytes == sizeof(workspace));
    return workspace;
}

int buDefragDisk(int drive, void *work)
{
    assert(work == workspace);
    ++defrags;
    return 0;
}

void *start_save(int drive, SaveFile *file, int *result)
{
    assert(drive == 1 && file == system_files);
    ++saves;
    *result = 0;
    return image;
}

void syFree(void *p)
{
    assert(p == workspace || p == image);
    last_freed = p;
    ++frees;
}

int write_card_program(int drive, const char *file, void *data, int blocks)
{
    assert(drive == 1);
    assert(!strcmp(file, "JETGRIND__VM") && data == vmu_program &&
           blocks == 30);
    ++programs;
    return 0;
}

int buSetFileAttr(int drive, const char *file, unsigned short header,
                  unsigned char copy)
{
    assert(drive == 1);
    assert(!strcmp(file, "JETGRIND__VM") && !header && copy == 255);
    ++attributes;
    return 0;
}

int previous_scene(void)
{
    return 0;
}
void njGetMatrix(float matrix[4][4])
{
    matrix[0][0] = 1;
}
void check_slots(SaveTask *save)
{
    assert(0);
}
float njSin(int angle)
{
    assert(0);
    return 0;
}
float njCos(int angle)
{
    assert(0);
    return 0;
}
Task *find_task(int id)
{
    assert(0);
    return 0;
}
void delete_task(Task *task)
{
    assert(0);
}
void request_reset(void)
{
    assert(0);
}
SoundEffect *play_effect(int type, Task *task, Vec3 *pos, int bank, int sound,
                         int channel)
{
    assert(0);
    return 0;
}
int buGetFileInfo(int drive, const char *file, FileInfo *info)
{
    assert(0);
    return 0;
}
int buIsExistFile(int drive, const char *file)
{
    assert(0);
    return 0;
}
int buGetFileSize(int drive, const char *file)
{
    assert(0);
    return 0;
}
int buLoadFile(int drive, const char *file, void *data, unsigned blocks)
{
    assert(0);
    return 0;
}
void njMemCopy(void *dest, const void *src, int size)
{
    assert(0);
}

int main(void)
{
    SaveTask save = {.state = SAVE_CHECK_SPACE};
    save_work.active = GRAFFITI_NONE;

    /* the system file takes 3 blocks and a byte, and 2 blocks are free. that
     * leaves it a block and a byte short, which blocks_needed rounds up to 2 */
    free_blocks = 2;
    file_bytes = 3 * VMU_BLOCK + 1;
    update_save(&save);
    assert(save.state == SAVE_SHOW_ERROR && save.message == CARD_NO_SPACE &&
           save.blocks_needed == 2);
    /* the 2 blocks of the save being replaced count as free. update_save then
     * asks before replacing it */
    save.state = SAVE_CHECK_SPACE;
    save.existing_size = 2 * VMU_BLOCK;
    update_save(&save);
    assert(save.state == CARD_CONFIRM && save.confirm_choice == CARD_YES);

    /* a card that already holds a VMU program gets only the system file. a
     * program under another name also sets the CARD_OTHER_PROGRAM message */
    save = (SaveTask){.state = CARD_BEGIN_TRANSFER};
    existing = "JETGRIND__VX";
    free_blocks = 34;
    update_save(&save);
    assert(save.state == CARD_WAIT_TRANSFER &&
           save.message == CARD_OTHER_PROGRAM && !save.write_program);
    update_save(&save);
    assert(save.state == SAVE_SHOW_RESULT && lcd == LCD_SUCCESS && saves == 1 &&
           !programs);
    save = (SaveTask){.state = CARD_BEGIN_TRANSFER};
    existing = "JETGRIND__VM";
    update_save(&save);
    assert(save.state == CARD_WAIT_TRANSFER && !save.message &&
           !save.write_program);
    update_save(&save);
    assert(frees == 2 && saves == 2 && !defrags);

    /* the 32 free blocks and the old save's 2 hold the system file's 4 and the
     * program's 30. a card with no VMU program and room for both is
     * defragmented before either file is written */
    save = (SaveTask){.state = CARD_BEGIN_TRANSFER,
                      .existing_size = 2 * VMU_BLOCK};
    existing = 0;
    free_blocks = 32;
    update_save(&save);
    assert(save.state == SAVE_WAIT_DEFRAG && save.write_program &&
           defrags == 1);
    busy = 1;
    update_save(&save);
    assert(save.state == SAVE_WAIT_DEFRAG && frees == 2 && saves == 2);
    busy = 0;
    update_save(&save);
    assert(last_freed == workspace);
    assert(save.state == CARD_WAIT_TRANSFER && saves == 3 && frees == 3 &&
           lcd == LCD_SAVING);
    update_save(&save);
    assert(last_freed == image);
    assert(save.state == SAVE_WAIT_PROGRAM && programs == 1 && frees == 4);
    update_save(&save);
    assert(save.state == SAVE_SHOW_RESULT && attributes == 1 &&
           lcd == LCD_SUCCESS);

    /* a failed program write sets no file attributes */
    save = (SaveTask){.state = SAVE_WAIT_PROGRAM, .timer = 80};
    error = -1;
    update_save(&save);
    assert(save.state == SAVE_SHOW_RESULT && !save.timer &&
           save.message == CARD_IO_ERROR && lcd == LCD_ERROR &&
           attributes == 1);
    ready = 0;
    save.state = CARD_WAIT_TRANSFER;
    update_save(&save);
    assert(save.state == SAVE_SHOW_ERROR && save.message == CARD_IO_ERROR &&
           lcd == LCD_ERROR);
    assert((save.task.flags & TASK_MATRIX) && save.task.matrix[0][0] == 1);
    return 0;
}
