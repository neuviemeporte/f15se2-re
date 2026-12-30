/* stsprit.c - drawing the sprites of the menus */
#include "stdata.h"
#include "stsprit.h"
#include "slot.h"

struct SpriteParams spriteParams = {
    0, 0, 0, 0, 0, 0, 0, 0,  /* bufPtr..height */
    {0, 0},                  /* pad10 */
    0x6D,                    /* byte12 */
    {0, 0, 0},               /* pad13 */
    0x3F,                    /* byte16 */
    0x01,                    /* byte17 */
    0x01,                    /* flags */
    0x01,                    /* transparent */
    {0x01, 0x00, 0x01, 0x00} /* pad1A */
};

void showSprite(int16 page, int16 x, int16 y, int16 src_x, int16 src_y, int16 width, int16 height) {
    spriteParams.bufPtr = spriteBitmapSegment;
    spriteParams.srcX = src_x;
    spriteParams.srcY = src_y;
    spriteParams.page = page;
    spriteParams.dstX = x;
    spriteParams.dstY = y;
    spriteParams.width = width;
    spriteParams.height = height;
    spriteParams.flags = 0x10;
    gfx_blitSprite(&spriteParams);
}
