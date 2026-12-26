// PROBE: shows which radio-chip register follows the voice. Current value, lowest and highest since MENU (or since open).
#include "app/userapp.h"
#include "driver/bk4819.h"

static const uint8_t REG[] = { 0x63, 0x64, 0x65, 0x67, 0x6F };
#define N ((int)sizeof(REG))

static uint16_t s_now[N], s_lo[N], s_hi[N];
static uint32_t s_next;
static bool     s_reset;

static void enter(void)
{
	s_reset = true;
	s_next = gAppsUptimeMs;
}

static void leave(void) { }

static AppsResult_t key(KEY_Code_t k)
{
	if (k == KEY_ACT_EXIT)
		return APPS_EXIT;
	if (k == KEY_ACT_MENU)
		s_reset = true;
	return APPS_STAY;
}

static char *hex4(char *o, uint16_t v)
{
	for (int s = 12; s >= 0; s -= 4)
		*o++ = "0123456789ABCDEF"[v >> s & 15];
	*o = 0;
	return o;
}

static AppsResult_t tick(bool full)
{
	char b[24];

	if (full)
		Clear("PROBE", "");
	if (!full && (int32_t)(gAppsUptimeMs - s_next) < 0)
		return APPS_STAY;
	s_next = gAppsUptimeMs + 100;

	for (int i = 0; i < N; i++) {
		s_now[i] = BK4819_ReadRegister(REG[i]);
		if (s_reset || s_now[i] < s_lo[i])
			s_lo[i] = s_now[i];
		if (s_reset || s_now[i] > s_hi[i])
			s_hi[i] = s_now[i];
	}
	s_reset = false;

	RadioState_t st = RADIO_State();
	Print(0, st == RADIO_TX ? "TX" : st == RADIO_RX_OPEN ? "RX" : "--", COLOR_ACCENT);
	Print(1, "REG NOW  LOW  HIGH", COLOR_DIM);
	for (int i = 0; i < N; i++) {
		char *o = b;
		*o++ = "0123456789ABCDEF"[REG[i] >> 4];
		*o++ = "0123456789ABCDEF"[REG[i] & 15];
		o = Put(o, "  ");
		o = Put(hex4(o, s_now[i]), " ");
		o = Put(hex4(o, s_lo[i]), " ");
		hex4(o, s_hi[i]);
		Print(2 + i, b, COLOR_TEXT);
	}
	Print(9, "MENU RESET  EXIT", COLOR_DIM);
	return APPS_STAY;
}

USER_APP_FULL("PROBE", enter, key, tick, leave, false, true, "MENU   RESET\nEXIT   LEAVE", 0);
