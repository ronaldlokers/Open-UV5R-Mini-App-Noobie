#ifndef FONT_H
#define FONT_H

#include <stdint.h>

typedef void (*FontFill_t)(int x, int y, int w, int h, uint16_t color);
uint16_t FONT_Mix(uint16_t bg, uint16_t fg, int level);   /* RGB565, level 0..3 */
/* One letter in the box x,y,w,h (to about 64 pixels each way); stroke in pixels; paints the whole box, bg included. */
void FONT_Char(char c, int x, int y, int w, int h, int stroke, uint16_t fg, uint16_t bg, FontFill_t fill);

#endif
