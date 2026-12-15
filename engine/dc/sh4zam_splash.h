/* the SH4ZAM logo, which the port shows at startup. the 384x256 logo is
 * compiled in as 48 RGB565 colors and a run-length stream of their indices */
#ifndef DC_SH4ZAM_SPLASH_H
#define DC_SH4ZAM_SPLASH_H

/* return the decoded texture's size in bytes: 512x256 texels of 2 bytes */
unsigned sh4zam_splash_texture_bytes(void);
/* decode the logo into out as 512x256 little-endian RGB565 texels, row by
 * row. columns 384 to 511 are black. it returns 1, or 0 without writing when
 * out is null or capacity is below sh4zam_splash_texture_bytes(). it returns
 * 0 for a malformed stream too, which can leave part of the logo in out */
int sh4zam_splash_decode_rgb565(unsigned char *out, unsigned capacity);

/* load the logo's texture into VRAM. it borrows 256 KiB + 31 bytes from
 * syMalloc to decode into, and frees them before it returns. it returns 1 when
 * the texture is loaded, or 0 if syMalloc, the decode or njLoadTexture fails.
 * if the texture is loaded already, it loads nothing */
int sh4zam_splash_load(void);
/* draw the logo if its texture is loaded, after setting njControl3D's flags
 * to 0. the logo is 300x200, centered on the 640x480 screen and behind the
 * fade task's quad. while wide_draw is set, it squeezes x by WIDE_X about
 * wide_anchor to keep the logo's shape at 16:9 */
void sh4zam_splash_draw(void);
/* release the texture if it is loaded, and otherwise do nothing */
void sh4zam_splash_release(void);

#endif
