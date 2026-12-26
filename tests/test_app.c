// The app itself on a computer: the firmware's real headers (.cache/fw), the radio faked here.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lock.c"
#include "text.c"
#include "meter.c"
#include "font.c"
#include "noobie.c"

uint32_t gAppsUptimeMs;
uint16_t gAppTickMs = 20;
static int      chan, radio, saves;
static Rec_t    disk;
static bool     have_disk;
static uint32_t claimed;

static bool used(int n) { return n == 0 || n == 2 || n == 40; }

void ST7735S_FillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t c)
{
	(void)c;
	assert(x + w <= 128 && y + h <= 128);
}

static bool claim(uint32_t m) { claimed |= m; return true; }
static void release(uint32_t m) { claimed &= ~m; }
static uint32_t load(uint32_t k, void *p, uint32_t n) { (void)k; if (!have_disk) return 0; memcpy(p, &disk, n); return n; }
static uint32_t store(uint32_t k, const void *p, uint32_t n) { (void)k; memcpy(&disk, p, n); have_disk = true; saves++; return n; }
static int  keylock(int set) { (void)set; return 0; }

static InputFeature_t   input;
static StorageFeature_t storage;
static MenuFeature_t    menus;

const void *SYS_Feature(uint16_t id, uint16_t rev)
{
	(void)rev;
	return id == SYS_FEATURE_INPUT ? (const void *)&input : id == SYS_FEATURE_STORE ? (const void *)&storage
	     : (const void *)&menus;
}

RadioState_t RADIO_State(void) { return (RadioState_t)radio; }
uint16_t     RADIO_Rssi(void) { return 2 * (160 - 80); }
void         RADIO_Beep(uint16_t hz, uint16_t ms) { (void)hz; (void)ms; }
uint16_t     BK4819_ReadRegister(uint8_t reg) { (void)reg; return (uint16_t)(gAppsUptimeMs * 37u % 4200u); }
uint8_t      BATTERY_Percent(void) { return 80; }
bool         APP_ChannelMode(void) { return true; }
void         APP_SetChannelMode(bool on) { (void)on; }
int          APP_Channel(void) { return chan; }
const char  *APP_ChannelName(void) { return chan == 2 ? "First aid post" : "Event Crew"; }
bool         APP_TuneChannel(int n) { if (!used(n)) return false; chan = n; return true; }
const Vfo_t *APP_Vfo(void) { static Vfo_t v; v.freq = 44605625u; return &v; }

static void run(int ms)
{
	for (int t = 0; t < ms; t += 20) {
		gAppsUptimeMs += 20;
		tick(false);
	}
}

static void press(KEY_Code_t k) { key(k); run(40); }
static void pin(void) { press(KEY_1); press(KEY_2); press(KEY_3); press(KEY_4); }

int main(void)
{
	input.claim = claim, input.release = release;
	storage.load = load, storage.save = store;
	menus.keylock = keylock;

	chan = 1;                                 /* the radio stands on an empty memory: found one, kept nothing */
	enter();
	run(2000);
	assert(chan == 2);
	assert(!have_disk);                       /* half a record would read as PIN 0000 */
	assert((claimed & INPUT_BIT(KEY_STAR)) && !(claimed & (INPUT_PTT | INPUT_BIT(KEY_MENU))));
	pin();
	pin();
	assert(have_disk && disk.pin[3] == 4);
	press(KEY_EXIT);

	press(KEY_UP);   run(2000); assert(chan == 40 && disk.channel == 40);
	press(KEY_UP);   run(3000); assert(chan == 0 && disk.channel == 0);     /* round, over 958 empty ones */
	press(KEY_DOWN); run(3000); assert(chan == 40);
	press(KEY_UP);   run(3000); assert(chan == 0);

	run(61000);
	assert(s_lock.st == ST_LOCKED);
	press(KEY_UP); press(KEY_DOWN); press(KEY_EXIT); press(KEY_1);
	assert(s_lock.st == ST_LOCKED && chan == 0);
	chan = 2;
	run(600);
	assert(chan == 0);                        /* taken away: back */
	radio = RADIO_RX_OPEN; run(1500);
	radio = RADIO_TX;      run(7200);
	radio = RADIO_RX;      run(200);

	leave();
	assert(!claimed);
	enter();
	assert(s_lock.st == ST_LOCKED);
	puts("app ok");
	return 0;
}
