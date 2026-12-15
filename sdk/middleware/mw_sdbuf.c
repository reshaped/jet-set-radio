/* which ring buffers are taken, and each one's bank number. the rings lie
 * in sound memory, where mwSbOpenPort places them by their banks */
#include <mw_sdbuf.h>
#include <string.h>

struct mw_snd_buf mwg_snd_buf[MW_SND_BUF_NUM];

void mwSndBufInit(void)
{
    int i;

    memset(mwg_snd_buf, 0, sizeof(mwg_snd_buf));
    for (i = 0; i < MW_SND_BUF_NUM; i++) {
        mwg_snd_buf[i].no = MW_SND_BUF_NO_FIRST - i;
    }
}

struct mw_snd_buf *mwSndBufCreate(void)
{
    int i;
    struct mw_snd_buf *found = NULL;

    for (i = 0; i < MW_SND_BUF_NUM; i++) {
        if (mwg_snd_buf[i].used == 0) {
            found = &mwg_snd_buf[i];
            found->used = 1;
            break;
        }
    }
    return found;
}

void mwSndBufDestroy(struct mw_snd_buf *buf)
{
    buf->used = 0;
}

int mwSndBufGetNo(struct mw_snd_buf *buf)
{
    return buf->no;
}

void mwSndBufSetNo(struct mw_snd_buf *buf, int no)
{
    buf->no = no;
}
