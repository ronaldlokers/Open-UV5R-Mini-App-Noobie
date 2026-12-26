/* NOOBIE: a home screen for a radio handed to volunteers. One channel, large; yellow idle, green receiving, red
 * sending; a PIN that leaves only PTT. Design and mockups: design/.
 *
 * The lock, name layout, meters and letters are in lock.c, text.c, meter.c and font.c (tested on a computer). This
 * file is the radio: keys, channel, storage and drawing.
 *
 * Based on LOCKEE from UV-5R-Mini-Apps by @michalsiman, https://github.com/MegaTheLEGEND/UV-5R-Mini-Apps
 * It guards against fingers: EXIT held at power-on still starts the normal screen. */
#include "app/userapp.h"
#include "store/channels.h"
#include "app/app.h"
#include "app/keys.h"
#include "app/appdata.h"
#include "app/input.h"
#include "app/menu.h"
#include "module/feature.h"
#include "radio/radio.h"
#include "driver/st7735s.h"
#include "driver/bk4819.h"
#include "ui/screen_apps.h"
#include "lock.h"
#include "text.h"
#include "meter.h"
#include "font.h"

#define APP_HOME    1
#define APP_VERSION "1.0"
#define APP_AUTHOR  "ronaldlokers"
#define APP_SYSTEM  "1.0.26"
#define APP_WARN    "Guards against fingers only: EXIT held at power-on starts the normal screen. Keep the PIN."

/* ponytail: level range guessed until probe/ has run on a radio; tune these three */
#define RX_LEVEL_REG 0        /* BK4819 register with the received loudness; 0: none, the signal bars fill the strip */
#define TX_LEVEL_REG 0x64
#define LEVEL_FLOOR  0
#define LEVEL_CEIL   4000

#define KEY_REC  0x4E4F4F31u  /* "NOO1" */
#define CHANNELS 999
#define LOW_BATT 15           /* percent: the idle strip says so */
#define COLS     30           /* graph columns while sending */
#define RX_COLS  16           /* and while receiving, beside the bars */
#define GRAPH_H  18
#define BLACK    RGB565(0x00, 0x00, 0x00)
#define WHITE    RGB565(0xFF, 0xFF, 0xFF)

enum { V_NEWPIN, V_AGAIN, V_PIN, V_WAIT, V_MENU, V_IDLE, V_RX, V_TX, V_NOSEND };

static const StorageFeature_t *s_store;
static const InputFeature_t   *s_input;
static const MenuFeature_t    *s_menu;
static Lock_t   s_lock;
static Hist_t   s_hist;
static bool     s_dirty;                  /* to be saved */
static bool     s_checked;                /* the channel has been tuned since opening */
static bool     s_owed;                   /* a wrong PIN not on disk yet: no next try until it is */
static bool     s_leaving;                /* to the radio's menu, once everything is saved */
static bool     s_none;                   /* every memory is empty */
static uint32_t s_wait_save, s_hold_ms, s_save_ms, s_level_ms, s_rssi_ms, s_tx_from;
static int      s_bars;
static int      s_view = -1;              /* as drawn */
static uint32_t s_top, s_body, s_strip, s_side;   /* what each part shows, as drawn */
static uint8_t  s_col[COLS];              /* graph heights, as drawn */
static char     s_name[2][NAME_MAX + 1];
static int      s_lines, s_line, s_letter;        /* the name, drawn one letter a tick */
static uint16_t s_paper, s_ink, s_strip_bg, s_strip_ink, s_dim;

/* ---- drawing */
static void box(int x, int y, int w, int h, uint16_t c)
{
	if (w > 0 && h > 0)
		ST7735S_FillRect((uint8_t)x, (uint8_t)y, (uint8_t)w, (uint8_t)h, c);
}

static int length(const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	return n;
}

/* letters w wide and h high, one pixel apart */
static void say(const char *t, int x, int y, int w, int h, int stroke, uint16_t fg, uint16_t bg)
{
	for (; *t; t++, x += w + 1)
		FONT_Char(*t, x, y, w, h, stroke, fg, bg, box);
}

static int wide(const char *t, int w) { return length(t) * (w + 1) - 1; }

static void centre(const char *t, int y, int w, int h, int stroke, uint16_t fg, uint16_t bg)
{
	say(t, (128 - wide(t, w)) / 2, y, w, h, stroke, fg, bg);
}

static void right(const char *t, int y, int w, int h, int stroke, uint16_t fg, uint16_t bg)
{
	say(t, 124 - wide(t, w), y, w, h, stroke, fg, bg);
}

/* v with at least `least` digits */
static char *number(char *o, uint32_t v, int least)
{
	char d[10];
	int n = 0;

	do
		d[n++] = (char)('0' + v % 10u);
	while ((v /= 10u) || n < least);
	while (n)
		*o++ = d[--n];
	*o = 0;
	return o;
}

static void channel_text(char *t)
{
	t[0] = 'C', t[1] = 'H', t[2] = ' ';
	number(t + 3, s_lock.rec.channel + 1u, 2);
}

/* a padlock at x,y: 9 wide, 11 high */
static void padlock(int x, int y, bool open, uint16_t fg, uint16_t bg)
{
	box(x + 1, y, 7, 5, fg);
	box(x + 3, y + 2, 3, 3, bg);
	if (open)
		box(x + 6, y + 3, 2, 2, bg);
	box(x, y + 5, 9, 6, fg);
	box(x + 4, y + 7, 1, 2, bg);
}

static void battery(int x, int y, int percent, uint16_t fg, uint16_t bg)
{
	box(x, y, 17, 10, fg);
	box(x + 2, y + 2, 13, 6, bg);
	box(x + 3, y + 3, percent * 11 / 100, 4, fg);
	box(x + 17, y + 3, 2, 4, fg);
}

static void colours(int view)
{
	bool night = s_lock.rec.night;
	uint16_t amber = RGB565(0xB8, 0x86, 0x0B);
	uint16_t yellow = RGB565(0xFF, 0xD5, 0x00), green = RGB565(0x00, 0x6B, 0x35), red = RGB565(0xC8, 0x00, 0x1E);

	s_paper = night ? BLACK : yellow;
	s_ink = night ? amber : BLACK;
	if (view == V_IDLE && s_lock.st == ST_OPEN && !night)
		s_paper = WHITE;
	s_strip_bg = s_paper;
	s_strip_ink = s_ink;
	s_dim = s_paper;
	if (view == V_WAIT || view == V_NOSEND) {
		s_paper = BLACK;
		s_ink = night ? amber : yellow;
	} else if (view == V_RX) {
		s_paper = night ? BLACK : green;
		s_ink = night ? RGB565(0x23, 0xA8, 0x5A) : WHITE;
		s_strip_bg = night ? RGB565(0x00, 0x3B, 0x1D) : WHITE;
		s_strip_ink = night ? RGB565(0x6F, 0xD6, 0x9A) : green;
		s_dim = night ? RGB565(0x17, 0x60, 0x39) : RGB565(0xB5, 0xD6, 0xC4);
	} else if (view == V_TX) {
		s_paper = night ? BLACK : red;
		s_ink = night ? RGB565(0xE8, 0x32, 0x3C) : WHITE;
		s_strip_bg = night ? RGB565(0x5A, 0x00, 0x0E) : BLACK;
		s_strip_ink = night ? RGB565(0xFF, 0x9A, 0x9A) : WHITE;
	}
}

/* the PIN screens' top line */
static void locked_bar(void)
{
	padlock(5, 5, false, s_ink, s_paper);
	say(s_lock.have ? "LOCKED" : "NOOBIE", 19, 5, 8, 11, 2, s_ink, s_paper);
}

static void draw_pin(int view)
{
	if (s_body != 1u + s_owed) {
		s_body = 1u + s_owed;
		locked_bar();
		centre(view == V_NEWPIN ? "NEW PIN" : view == V_AGAIN ? "PIN AGAIN" : "ENTER PIN", 27, 11, 17, 3, s_ink, s_paper);
		box(0, 98, 128, 2, s_ink);
		box(0, 100, 128, 28, s_paper);
		centre(s_owed ? "SAVING" : view == V_PIN ? "EXIT: BACK" : "4 DIGITS", 108, 8, 11, 2, s_ink, s_paper);
	}
	if (s_side == s_lock.in_n)
		return;
	s_side = s_lock.in_n;
	for (int i = 0; i < 4; i++) {
		int x = 8 + 29 * i;
		box(x, 54, 25, 32, s_ink);
		if (i < s_lock.in_n)
			box(x + 8, 65, 9, 10, s_paper);
		else if (i == s_lock.in_n) {
			box(x + 3, 57, 19, 26, s_lock.rec.night ? BLACK : WHITE);
			box(x + 7, 78, 11, 3, s_ink);
		} else
			box(x + 1, 55, 23, 30, s_paper);
	}
}

static void draw_wait(void)
{
	uint32_t s = (s_lock.wait_ms + 999u) / 1000u;

	if (s_body != 1) {
		s_body = 1;
		locked_bar();
		centre("WRONG PIN", 27, 11, 17, 3, s_ink, s_paper);
		box(0, 98, 128, 30, s_ink);
		centre("3 TRIES USED", 107, 8, 11, 2, s_paper, s_ink);
	}
	if (s_side != s) {
		char t[8];
		char *o = number(t, s / 60u, 1);
		*o++ = ':';
		number(o, s % 60u, 2);
		s_side = s;
		centre(t, 54, 18, 34, 6, s_lock.rec.night ? s_ink : WHITE, s_paper);
	}
}

static void draw_menu(void)
{
	static const char *const ROW[ROWS] = { "CHANNEL", "NIGHT MODE", "CHANGE PIN", "RADIO MENU", "LOCK" };
	uint32_t key = 1u + s_lock.sel + ((uint32_t)s_lock.rec.night << 4) + ((uint32_t)s_lock.rec.channel << 8);

	if (s_body == key)
		return;
	s_body = key;
	char t[8] = "1/5";
	t[0] = (char)('1' + s_lock.sel);
	box(0, 0, 128, 17, s_ink);
	say("MENU", 5, 3, 8, 11, 2, s_paper, s_ink);
	right(t, 3, 8, 11, 2, s_paper, s_ink);
	for (int i = 0; i < ROWS; i++) {
		int y = 19 + 22 * i;
		bool on = i == s_lock.sel;
		uint16_t fg = on ? s_paper : s_ink, bg = on ? s_ink : s_paper;
		box(0, y - 2, 128, 22, s_paper);
		box(3, y, 122, 20, bg);
		say(ROW[i], 6, y + 5, 7, 11, 2, fg, bg);
		if (i == ROW_CHANNEL) {
			number(t, s_lock.rec.channel + 1u, 2);
			right(t, y + 5, 7, 11, 2, fg, bg);
		} else if (i == ROW_NIGHT)
			right(s_lock.rec.night ? "ON" : "OFF", y + 5, 7, 11, 2, fg, bg);
		if (!on && i < ROWS - 1)
			box(5, y + 20, 118, 1, s_ink);
	}
}

/* the top line of the home screens */
static void draw_top(int view)
{
	bool open = s_lock.st == ST_OPEN, bar = view == V_IDLE && open;
	int percent = BATTERY_Percent();
	uint32_t key = 1u + (uint32_t)percent + ((uint32_t)s_lock.rec.channel << 8) + ((uint32_t)open << 20);

	if (s_top == key)
		return;
	s_top = key;
	uint16_t bg = bar ? (s_lock.rec.night ? BLACK : s_ink) : s_paper;
	uint16_t fg = bar ? (s_lock.rec.night ? s_ink : RGB565(0xFF, 0xD5, 0x00)) : s_ink;
	box(0, 0, 128, 17, bg);
	if (bar) {
		padlock(5, 3, true, fg, bg);
		say("UNLOCKED", 19, 3, 7, 11, 2, fg, bg);
	} else {
		char t[8];
		channel_text(t);
		say(t, 4, 5, 7, 11, 2, fg, bg);
		padlock(92, 4, open, fg, bg);
	}
	battery(107, bar ? 4 : 5, percent, fg, bg);
}

static void name_start(void)
{
	s_lines = TEXT_Lines(s_none ? "NO CHANNEL" : APP_ChannelName(), s_lock.rec.channel + 1, s_name);
	s_line = s_letter = 0;
}

/* one letter of the name: a big one takes a while */
static void name_step(void)
{
	if (s_line >= s_lines)
		return;
	const char *t = s_name[s_line];
	int n = length(t), step = 121 / n;
	if (step > 24)
		step = 24;
	int w = step - 1, h = s_lines == 2 ? 30 : 40, stroke = w / 4;
	int y = s_lines == 2 ? 20 + 34 * s_line : 33;
	stroke = stroke > 5 ? 5 : stroke < 1 ? 1 : stroke;
	FONT_Char(t[s_letter], (128 - wide(t, w)) / 2 + step * s_letter, y, w, h, stroke, s_ink, s_paper, box);
	if (++s_letter >= n)
		s_letter = 0, s_line++;
}

static void draw_name(void)
{
	uint32_t key = 1u + s_lock.rec.channel + ((uint32_t)s_none << 16);

	for (const char *n = APP_ChannelName(); *n; n++)   /* renamed, or the radio was elsewhere when last drawn */
		key = key * 31u + (uint8_t)*n;

	if (s_body != key) {
		s_body = key;
		box(0, 17, 128, 72, s_paper);
		name_start();
	}
	name_step();
}

static void triangle(int x, int y, int dir, uint16_t c)
{
	for (int i = 0; i < 5; i++)
		box(x - i, y + dir * i, 1 + 2 * i, 1, c);
}

static void draw_idle(void)
{
	bool open = s_lock.st == ST_OPEN;
	int percent = BATTERY_Percent();
	const Vfo_t *v = APP_Vfo();
	uint32_t freq = v ? v->freq : 0;
	uint32_t key = percent <= LOW_BATT ? 0x80000000u + (uint32_t)percent : 1u + freq;

	if (open)
		key = 1u + s_lock.rec.channel;
	if (s_strip == key)
		return;
	s_strip = key;
	if (open) {
		uint16_t bg = s_lock.rec.night ? BLACK : s_ink;
		uint16_t fg = s_lock.rec.night ? s_ink : RGB565(0xFF, 0xD5, 0x00);
		char t[8];
		channel_text(t);
		box(0, 89, 128, 39, bg);
		triangle(12, 98, 1, fg);
		triangle(12, 119, -1, fg);
		say(t, 24, 97, 10, 23, 4, fg, bg);
		right("MENU", 104, 6, 10, 2, s_lock.rec.night ? s_ink : WHITE, bg);
	} else if (percent <= LOW_BATT) {
		char t[8];
		char *o = number(t, (uint32_t)percent, 1);
		o[0] = '%', o[1] = 0;
		uint16_t bg = s_lock.rec.night ? s_ink : BLACK, fg = s_lock.rec.night ? BLACK : RGB565(0xFF, 0xD5, 0x00);
		box(0, 89, 128, 39, bg);
		centre("LOW BATTERY", 93, 8, 11, 2, fg, bg);
		centre(t, 108, 10, 17, 3, fg, bg);
	} else {
		char t[12];
		char *o = number(t, freq / 100000u, 1);
		*o++ = '.';
		number(o, freq / 100u % 1000u, 3);
		box(0, 89, 128, 2, s_ink);
		box(0, 91, 128, 37, s_paper);
		say("READY", 4, 104, 7, 11, 2, s_ink, s_paper);
		right(t, 104, 7, 11, 2, s_ink, s_paper);
	}
}

/* the graph's columns that changed: n of them from x, the newest at the right */
static void graph(int x, int n)
{
	for (int i = 0; i < n; i++) {
		int h = METER_At(&s_hist, HIST - n + i);
		if (h < 1)
			h = 1;
		if (h == s_col[i])
			continue;
		box(x + 4 * i, 125 - GRAPH_H, 3, GRAPH_H - h, s_strip_bg);
		box(x + 4 * i, 125 - h, 3, h, s_strip_ink);
		s_col[i] = (uint8_t)h;
	}
}

static void draw_rx(void)
{
	bool loud = RX_LEVEL_REG != 0;

	if (!s_strip) {
		s_strip = 1;
		box(0, 89, 128, 39, s_strip_bg);
		say("RECEIVING", 4, 93, 7, 11, 2, s_strip_ink, s_strip_bg);
	}
	if (s_side != 1u + (uint32_t)s_bars) {
		s_side = 1u + (uint32_t)s_bars;
		char t[4] = "0/5";
		t[0] = (char)('0' + s_bars);
		right(t, 93, 7, 11, 2, s_strip_ink, s_strip_bg);
		for (int i = 0; i < 5; i++) {
			int w = loud ? 7 : 22, x = loud ? 5 + 9 * i : 5 + 24 * i, h = 6 + 3 * i;
			box(x, 125 - h, w, h, i < s_bars ? s_strip_ink : s_dim);
		}
	}
	if (loud)
		graph(61, RX_COLS);
}

static void draw_tx(void)
{
	uint32_t s = (gAppsUptimeMs - s_tx_from) / 1000u;

	if (!s_strip) {
		s_strip = 1;
		box(0, 89, 128, 39, s_strip_bg);
		say("SENDING", 4, 93, 7, 11, 2, s_strip_ink, s_strip_bg);
	}
	if (s_side != 1u + s) {
		s_side = 1u + s;
		char t[12];
		char *o = number(t, s / 60u, 1);
		*o++ = ':';
		number(o, s % 60u, 2);
		box(80, 93, 44 - wide(t, 7), 11, s_strip_bg);
		right(t, 93, 7, 11, 2, s_strip_ink, s_strip_bg);
	}
	graph(4, COLS);
}

/* the radio said no, or the time ran out: its own words, so nobody talks into a dead radio */
static void draw_nosend(const char *why)
{
	if (s_body)
		return;
	s_body = 1;
	centre("NOT SENDING", 40, 10, 20, 3, s_ink, s_paper);
	centre(why, 72, 5, 9, 1, s_ink, s_paper);
	centre("LET GO OF PTT", 107, 8, 11, 2, s_ink, s_paper);
}

static void draw(bool full)
{
	RadioState_t r = RADIO_State();
	bool home = s_lock.st == ST_LOCKED || s_lock.st == ST_OPEN;
	const char *why = APP_TxRefused();
	int view = r == RADIO_TX ? V_TX
	         : why ? V_NOSEND
	         : home ? (r == RADIO_RX_OPEN ? V_RX : V_IDLE)
	         : s_lock.st == ST_MENU ? V_MENU
	         : s_lock.st == ST_PIN ? (s_lock.wait_ms ? V_WAIT : V_PIN)
	         : s_lock.st == ST_NEWPIN ? V_NEWPIN : V_AGAIN;
	static uint32_t was;                  /* what else changes every colour */
	uint32_t now = (uint32_t)view | (uint32_t)s_lock.rec.night << 8 | (uint32_t)(s_lock.st == ST_OPEN) << 9;

	if (full || s_view < 0 || was != now) {
		if (view == V_TX && s_view != V_TX)
			s_tx_from = gAppsUptimeMs;
		if (view != s_view)
			s_hist = (Hist_t){ 0 };
		s_view = view;
		was = now;
		colours(view);
		box(0, 0, 128, 128, s_paper);
		s_top = s_body = s_strip = 0;
		s_side = 0xFFFFFFFFu;
		for (int i = 0; i < COLS; i++)
			s_col[i] = 0;
	}
	switch (view) {
	case V_NEWPIN:
	case V_AGAIN:
	case V_PIN:  draw_pin(view); return;
	case V_WAIT: draw_wait(); return;
	case V_NOSEND: draw_nosend(why); return;
	case V_MENU: draw_menu(); return;
	}
	draw_top(view);
	draw_name();
	if (view == V_RX)
		draw_rx();
	else if (view == V_TX)
		draw_tx();
	else
		draw_idle();
}

/* ---- keeping it: nothing before there is a PIN, or a half-made record would read as PIN 0000 */
static void save(void)
{
	s_dirty = s_lock.have && s_store && s_store->save(KEY_REC, &s_lock.rec, sizeof s_lock.rec) != sizeof s_lock.rec;
	if (!s_dirty)
		s_owed = false;
	s_save_ms = 0;
}

/* not at once: stepping through channels is one write, not one a step (the firmware takes one in 5 s) */
static void keep(void)
{
	s_dirty = s_lock.have;
	s_save_ms = 0;
}

/* ---- the channel: always a memory with something in it */
/* to the next used memory from n (n itself not counted). The firmware's search reads each empty slot once. */
static void step(int n, int dir)
{
	n = CHANNEL_Next(n, dir);
	s_none = n < 0 || !APP_TuneChannel(n);
	if (!s_none && s_lock.rec.channel != n) {
		s_lock.rec.channel = (uint16_t)n;
		keep();
	}
}

/* back to the channel if anything (the web page, CHIRP, the radio's menu) took it away */
static void hold(void)
{
	if (!APP_ChannelMode())
		APP_SetChannelMode(true);
	/* tuned once after opening too: the radio can stand on a memory emptied since */
	if (s_checked && !s_none && APP_ChannelMode() && APP_Channel() == (int)s_lock.rec.channel)
		return;
	s_checked = true;
	step((int)s_lock.rec.channel - 1, 1);      /* the stored one if it is used, else the next */
}

/* ---- the app */
#define KEYS_USED (INPUT_PTT | INPUT_BIT(KEY_MENU) | INPUT_BIT(KEY_UP) | INPUT_BIT(KEY_DOWN) | INPUT_BIT(KEY_EXIT) | \
                   INPUT_BIT(KEY_0) | INPUT_BIT(KEY_1) | INPUT_BIT(KEY_2) | INPUT_BIT(KEY_3) | INPUT_BIT(KEY_4) | \
                   INPUT_BIT(KEY_5) | INPUT_BIT(KEY_6) | INPUT_BIT(KEY_7) | INPUT_BIT(KEY_8) | INPUT_BIT(KEY_9))

static void enter(void)
{
	Rec_t rec;
	bool found;

	s_store = (const StorageFeature_t *)SYS_Feature(SYS_FEATURE_STORE, 1);
	s_input = (const InputFeature_t *)SYS_Feature(SYS_FEATURE_INPUT, 1);
	s_menu = (const MenuFeature_t *)SYS_Feature(SYS_FEATURE_MENU, 1);
	if (s_input)
		s_input->claim(INPUT_ALL & ~KEYS_USED);   /* * # =, A/B, V/M, flashlight: the radio never sees them */
	found = s_store && s_store->load(KEY_REC, &rec, sizeof rec) == sizeof rec;
	LOCK_Init(&s_lock, found ? &rec : 0);
	if (!s_lock.have && APP_Channel() >= 0)
		s_lock.rec.channel = (uint16_t)APP_Channel();
	s_dirty = s_none = s_checked = s_owed = s_leaving = false;
	s_hold_ms = 500u;                      /* at the first tick */
	s_save_ms = s_level_ms = 0;
	s_rssi_ms = 200u;
	s_view = -1;
}

static void leave(void)
{
	if (s_dirty)
		save();
	if (s_input)
		s_input->release(INPUT_ALL & ~KEYS_USED);
}

static AppsResult_t key(KEY_Code_t k)
{
	int d = KEY_Digit(k);
	LKey_t l;

	if (s_leaving || (s_owed && d >= 0))
		return APPS_STAY;
	if (d >= 0)
		l = LK_DIGIT;
	else if (k == KEY_ACT_MENU)
		l = LK_MENU;
	else if (k == KEY_ACT_EXIT)
		l = LK_EXIT;
	else if (k == KEY_ACT_UP)
		l = LK_UP;
	else if (k == KEY_ACT_DOWN)
		l = LK_DOWN;
	else
		return APPS_STAY;
	switch (LOCK_Key(&s_lock, l, d)) {
	case ACT_SAVE:       save(); break;
	case ACT_UP:         if (RADIO_State() != RADIO_TX) step(s_lock.rec.channel, 1); break;
	case ACT_DOWN:       if (RADIO_State() != RADIO_TX) step(s_lock.rec.channel, -1); break;
	case ACT_WRONG:      RADIO_Beep(400, 200); s_owed = true; s_wait_save = 0; save(); break;
	case ACT_RADIO_MENU:                     /* coming back starts the app again, locked, from what is saved */
		if (s_dirty)
			save();
		if (!s_dirty)
			return APPS_EXIT;
		s_leaving = true;
		s_wait_save = 0;
		break;
	default:             break;
	}
	return APPS_STAY;                        /* never EXIT: nothing else leaves this screen */
}

static AppsResult_t tick(bool full)
{
	uint32_t ms = APP_TICK_MS;
	RadioState_t r = RADIO_State();

	if (s_menu && s_menu->keylock(-1))
		s_menu->keylock(0);                  /* * held would otherwise shut out MENU too */
	if (LOCK_Tick(&s_lock, ms) == ACT_SAVE)
		save();
	if (s_dirty && (s_save_ms += ms) >= 1000u)
		save();                              /* quiet for a second, or refused: again */
	if (r != RADIO_TX) {
		if ((s_hold_ms += ms) >= 500u) {
			s_hold_ms = 0;
			hold();
		}
	}
	if ((s_rssi_ms += ms) >= 200u) {
		s_rssi_ms = 0;
		s_bars = METER_Bars(RADIO_Rssi() / 2 - 160);
	}
	if ((s_level_ms += ms) >= 60u) {
		int reg = r == RADIO_TX ? TX_LEVEL_REG : r == RADIO_RX_OPEN ? RX_LEVEL_REG : 0;
		s_level_ms = 0;
		if (reg)
			METER_Push(&s_hist, METER_Height(BK4819_ReadRegister(reg), LEVEL_FLOOR, LEVEL_CEIL, GRAPH_H));
	}
	draw(full);
	if ((s_owed || s_leaving) && (s_wait_save += ms) >= 6000u)
		s_dirty = s_owed = false;            /* the flash will not take it: never stuck on that */
	return s_leaving && !s_dirty ? APPS_EXIT : APPS_STAY;
}

static bool own_rx(void) { return true; }    /* dual watch waits, and a call does not cover it */

/* The web page looks for the app's line in a file that says USER_APP( outside a comment, and does not know the _FULL
 * form (web/lib/userapp.js, mainOf): without this, an app of several files is refused. */
_Static_assert(1, "USER_APP() is below");

USER_APP_FULL("NOOBIE", enter, key, tick, leave, false, true,
              "PTT  TRANSMIT\nKNOB  VOLUME\nMENU  OWNER PIN\n\nUNLOCKED:\nUP/DN  CHANNEL\nMENU  SETTINGS",
              own_rx);
