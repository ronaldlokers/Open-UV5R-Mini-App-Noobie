// The app's own letters: lines on an 8 x 12 grid, drawn thick with soft edges. Integers only.
#include <stdbool.h>
#include "font.h"

// Each point is one byte, x (0..8) in the high half and y (0..C) in the low. UP lifts the pen, END closes a glyph.
#define UP  0xFF
#define END 0xFE
static const char ORDER[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./:% ";
static const uint8_t GLYPHS[] = {
	0x0C,0x02,0x20,0x60,0x82,0x8C,UP,0x07,0x87,END,                              /* A */
	0x00,0x60,0x82,0x84,0x66,0x06,UP,0x66,0x88,0x8A,0x6C,0x0C,0x00,END,          /* B */
	0x82,0x60,0x20,0x02,0x0A,0x2C,0x6C,0x8A,END,                                 /* C */
	0x00,0x50,0x83,0x89,0x5C,0x0C,0x00,END,                                      /* D */
	0x80,0x00,0x0C,0x8C,UP,0x06,0x66,END,                                        /* E */
	0x80,0x00,0x0C,UP,0x06,0x66,END,                                             /* F */
	0x82,0x60,0x20,0x02,0x0A,0x2C,0x6C,0x8A,0x86,0x46,END,                       /* G */
	0x00,0x0C,UP,0x80,0x8C,UP,0x06,0x86,END,                                     /* H */
	0x40,0x4C,END,                                                               /* I */
	0x80,0x8A,0x6C,0x2C,0x0A,0x08,END,                                           /* J */
	0x00,0x0C,UP,0x80,0x07,UP,0x25,0x8C,END,                                     /* K */
	0x00,0x0C,0x8C,END,                                                          /* L */
	0x0C,0x00,0x46,0x80,0x8C,END,                                                /* M */
	0x0C,0x00,0x8C,0x80,END,                                                     /* N */
	0x20,0x60,0x82,0x8A,0x6C,0x2C,0x0A,0x02,0x20,END,                            /* O */
	0x0C,0x00,0x60,0x82,0x85,0x67,0x07,END,                                      /* P */
	0x20,0x60,0x82,0x8A,0x6C,0x2C,0x0A,0x02,0x20,UP,0x58,0x8C,END,               /* Q */
	0x0C,0x00,0x60,0x82,0x85,0x67,0x07,UP,0x47,0x8C,END,                         /* R */
	0x82,0x60,0x20,0x02,0x04,0x26,0x66,0x88,0x8A,0x6C,0x2C,0x0A,END,             /* S */
	0x00,0x80,UP,0x40,0x4C,END,                                                  /* T */
	0x00,0x0A,0x2C,0x6C,0x8A,0x80,END,                                           /* U */
	0x00,0x4C,0x80,END,                                                          /* V */
	0x00,0x0C,0x46,0x8C,0x80,END,                                                /* W */
	0x00,0x8C,UP,0x80,0x0C,END,                                                  /* X */
	0x00,0x46,0x80,UP,0x46,0x4C,END,                                             /* Y */
	0x00,0x80,0x0C,0x8C,END,                                                     /* Z */
	0x20,0x60,0x82,0x8A,0x6C,0x2C,0x0A,0x02,0x20,UP,0x63,0x29,END,               /* 0 */
	0x13,0x40,0x4C,END,                                                          /* 1 */
	0x02,0x20,0x60,0x82,0x84,0x0C,0x8C,END,                                      /* 2 */
	0x02,0x20,0x60,0x82,0x84,0x66,0x36,UP,0x66,0x88,0x8A,0x6C,0x2C,0x0A,END,     /* 3 */
	0x60,0x08,0x88,UP,0x60,0x6C,END,                                             /* 4 */
	0x80,0x00,0x05,0x65,0x87,0x8A,0x6C,0x2C,0x0A,END,                            /* 5 */
	0x70,0x30,0x03,0x0A,0x2C,0x6C,0x8A,0x88,0x66,0x06,END,                       /* 6 */
	0x00,0x80,0x3C,END,                                                          /* 7 */
	0x20,0x60,0x82,0x84,0x66,0x26,0x04,0x02,0x20,UP,0x26,0x08,0x0A,0x2C,0x6C,0x8A,0x88,0x66,END, /* 8 */
	0x86,0x26,0x04,0x02,0x20,0x60,0x82,0x89,0x5C,0x1C,END,                       /* 9 */
	0x16,0x76,END,                                                               /* - */
	0x4C,0x4C,END,                                                               /* . */
	0x0C,0x80,END,                                                               /* / */
	0x43,0x43,UP,0x49,0x49,END,                                                  /* : */
	0x0C,0x80,UP,0x11,0x12,UP,0x7A,0x7B,END,                                    /* % */
	END,                                                                         /* space */
};

uint16_t FONT_Mix(uint16_t bg, uint16_t fg, int level)
{
	int r = ((bg >> 11) * (3 - level) + (fg >> 11) * level) / 3;
	int g = ((bg >> 5 & 63) * (3 - level) + (fg >> 5 & 63) * level) / 3;
	int b = ((bg & 31) * (3 - level) + (fg & 31) * level) / 3;

	return (uint16_t)(r << 11 | g << 5 | b);
}

static const uint8_t *find(char c)
{
	if (c >= 'a' && c <= 'z')
		c = (char)(c - 32);
	const uint8_t *g = GLYPHS;
	for (int i = 0; ORDER[i]; i++) {
		if (ORDER[i] == c)
			return g;
		while (*g++ != END) { }
	}
	return find('-');
}

#define SEGS 20
typedef struct { int16_t ax, ay, bx, by; } Seg_t;   /* 1/16 pixel, in the box */

/* The squared distance from p to the segment, or far when p is more than r outside its box. */
static int dist2(const Seg_t *s, int px, int py, int r)
{
	int x0 = s->ax < s->bx ? s->ax : s->bx, x1 = s->ax ^ s->bx ^ x0;
	int y0 = s->ay < s->by ? s->ay : s->by, y1 = s->ay ^ s->by ^ y0;

	if (px < x0 - r || px > x1 + r || py < y0 - r || py > y1 + r)
		return 0x7FFFFFFF;

	int dx = s->bx - s->ax, dy = s->by - s->ay, len = dx * dx + dy * dy;
	int dot = (px - s->ax) * dx + (py - s->ay) * dy;
	int qx = s->ax, qy = s->ay;

	if (len && dot >= len)
		qx = s->bx, qy = s->by;
	else if (dot > 0)
		qx += dx * dot / len, qy += dy * dot / len;   /* fits 32 bits for boxes to about 64 pixels */
	return (px - qx) * (px - qx) + (py - qy) * (py - qy);
}

void FONT_Char(char c, int x, int y, int w, int h, int stroke, uint16_t fg, uint16_t bg, FontFill_t fill)
{
	Seg_t seg[SEGS];
	int   n = 0;
	const uint8_t *g = find(c);

	int16_t lx = 0, ly = 0;   /* the point before */

	for (bool pen = false; *g != END; g++) {
		if (*g == UP) {
			pen = false;
			continue;
		}
		int16_t qx = (int16_t)(stroke * 8 + (*g >> 4) * (w - stroke) * 2);
		int16_t qy = (int16_t)(stroke * 8 + (*g & 15) * (h - stroke) * 4 / 3);
		if (pen && n < SEGS)
			seg[n++] = (Seg_t){ lx, ly, qx, qy };
		lx = qx, ly = qy;
		pen = true;
	}

	int r3 = stroke * 8 - 4, r2 = stroke * 8, r1 = stroke * 8 + 4;

	for (int j = 0; j < h; j++) {
		int      from = 0;
		uint16_t run = bg;
		for (int i = 0; i <= w; i++) {
			uint16_t col = bg;
			if (i < w) {
				int best = 0x7FFFFFFF;
				for (int k = 0; k < n; k++) {
					int d = dist2(&seg[k], i * 16 + 8, j * 16 + 8, r1);
					if (d < best)
						best = d;
				}
				int level = best <= r3 * r3 ? 3 : best <= r2 * r2 ? 2 : best <= r1 * r1 ? 1 : 0;
				col = FONT_Mix(bg, fg, level);
			}
			if (i == w || (i && col != run)) {
				fill(x + from, y + j, i - from, 1, run);
				from = i;
			}
			run = col;
		}
	}
}
