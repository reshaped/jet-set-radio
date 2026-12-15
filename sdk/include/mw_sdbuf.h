/* the ring buffers the middleware's stream sound plays from: each is one of
 * the sound library's SDE_DATA_TYPE_PSTM_RING_BUF banks */
#ifndef MW_SDBUF_H
#define MW_SDBUF_H

/* how many ring buffers the middleware has */
#define MW_SND_BUF_NUM 8
/* the first ring's bank number. each ring after it has a number one
 * lower */
#define MW_SND_BUF_NO_FIRST 15

struct mw_snd_buf {
    int used; /* 1 while it is taken, and 0 otherwise */
    int no; /* its bank number */
};
extern struct mw_snd_buf mwg_snd_buf[MW_SND_BUF_NUM];

/* mark every ring buffer free, and give each its bank number */
void mwSndBufInit(void);
/* take the first free ring buffer, or return null when none is free */
struct mw_snd_buf *mwSndBufCreate(void);
/* mark buf free */
void mwSndBufDestroy(struct mw_snd_buf *buf);
/* buf's bank number */
int mwSndBufGetNo(struct mw_snd_buf *buf);
/* set buf's bank number to no. nothing calls it */
void mwSndBufSetNo(struct mw_snd_buf *buf, int no);

#endif
