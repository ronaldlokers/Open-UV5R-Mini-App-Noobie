#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "font.c"

#define BG 0x0000
#define FG 0xFFFF
static uint16_t px[128][128];
static uint8_t  hits[128][128];
static int      calls;

static void fill(int x, int y, int w, int h, uint16_t c)
{
	calls++;
	assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 128 && y + h <= 128);
	for (int j = y; j < y + h; j++)
		for (int i = x; i < x + w; i++)
			px[j][i] = c, hits[j][i]++;
}

static void draw(char c, int x, int y, int w, int h, int s)
{
	memset(px, 0x55, sizeof(px));
	memset(hits, 0, sizeof(hits));
	calls = 0;
	FONT_Char(c, x, y, w, h, s, FG, BG, fill);
}

static const char ALL[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./:";

static void sheet(const char *file)   /* every letter, to look at */
{
	static uint8_t img[120][320];
	for (int y = 0; y < 120; y++)
		memset(img[y], 0, sizeof(img[y]));
	for (int i = 0; ALL[i]; i++) {
		draw(ALL[i], 0, 0, 14, 28, 4);
		for (int y = 0; y < 28; y++)
			for (int x = 0; x < 14; x++)
				img[y + 2 + (i / 20) * 32][x + 2 + (i % 20) * 16] = (uint8_t)(px[y][x] >> 8);
		draw(ALL[i], 0, 0, 8, 14, 2);
		for (int y = 0; y < 14; y++)
			for (int x = 0; x < 8; x++)
				img[y + 68 + (i / 20) * 18][x + 2 + (i % 20) * 10] = (uint8_t)(px[y][x] >> 8);
	}
	FILE *f = fopen(file, "wb");
	assert(f);
	fprintf(f, "P5 320 120 255\n");
	fwrite(img, 1, sizeof(img), f);
	fclose(f);
}

int main(void)
{
	assert(FONT_Mix(BG, FG, 0) == BG && FONT_Mix(BG, FG, 3) == FG);

	draw('I', 0, 0, 20, 30, 6);  assert(px[15][10] == FG && px[15][1] == BG);
	draw('O', 0, 0, 20, 30, 4);  assert(px[15][10] == BG && px[15][2] == FG);

	draw(' ', 0, 0, 20, 30, 4);
	for (int y = 0; y < 30; y++)
		for (int x = 0; x < 20; x++)
			assert(px[y][x] == BG);

	for (int i = 0; ALL[i]; i++) {   /* the box, the whole box and nothing but the box */
		draw(ALL[i], 3, 5, 20, 30, 4);
		for (int y = 0; y < 128; y++)
			for (int x = 0; x < 128; x++)
				assert(hits[y][x] == (x >= 3 && x < 23 && y >= 5 && y < 35));
	}

	static uint16_t shot[40][20][30];
	for (int i = 0; ALL[i]; i++) {
		int lit = 0;
		draw(ALL[i], 0, 0, 20, 30, 4);
		for (int y = 0; y < 30; y++) {
			memcpy(shot[i][0] + y * 20, px[y], 20 * sizeof(uint16_t));
			for (int x = 0; x < 20; x++)
				lit += px[y][x] == FG;
		}
		assert(lit > 0);
		if (i < 36)
			for (int j = 0; j < i; j++)
				assert(memcmp(shot[i], shot[j], sizeof(shot[i])));
	}

	uint16_t first[30][128];
	const char *pair[][2] = { { "A", "a" }, { "-", "#" } };
	for (int i = 0; i < 2; i++) {
		draw(pair[i][0][0], 0, 0, 20, 30, 4);
		memcpy(first, px, sizeof(first));
		draw(pair[i][1][0], 0, 0, 20, 30, 4);
		assert(!memcmp(first, px, sizeof(first)));
	}

	draw('A', 0, 0, 20, 30, 4);  assert(calls <= 200);

	draw('-', 0, 0, 20, 30, 4);  memcpy(first, px, sizeof(first));
	draw('%', 0, 0, 20, 30, 4);  assert(memcmp(first, px, sizeof(first)));   /* low battery shows one */

	sheet("build/font.ppm");
	puts("font ok");
	return 0;
}
