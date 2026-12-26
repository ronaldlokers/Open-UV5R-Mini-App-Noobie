// The PIN lock: which screen the radio is on and what a key does there. No radio calls, so it is tested on a computer.
#include "lock.h"

#define WAIT_MS  60000u   /* after three wrong PINs */
#define IDLE_MS  60000u   /* without a key: locked again */
#define TRIES    3

static void go(Lock_t *l, State_t st)
{
	l->st = st;
	l->in_n = 0;
}

static bool valid(const Rec_t *r)
{
	for (int i = 0; i < 4; i++)
		if (r->pin[i] > 9)
			return false;
	return r->channel < 999 && r->night <= 1;
}

void LOCK_Init(Lock_t *l, const Rec_t *saved)
{
	*l = (Lock_t){ 0 };
	l->have = saved && valid(saved);
	if (l->have)
		l->rec = *saved;
	l->wait_ms = l->rec.fails >= TRIES ? WAIT_MS : 0;
	l->st = l->have ? ST_LOCKED : ST_NEWPIN;
}

static bool same(const uint8_t *a, const uint8_t *b)
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

static Act_t entered(Lock_t *l)   /* four digits are in */
{
	l->in_n = 0;
	if (l->st == ST_NEWPIN) {
		for (int i = 0; i < 4; i++)
			l->first[i] = l->in[i];
		l->st = ST_AGAIN;
		return ACT_NONE;
	}
	if (l->st == ST_AGAIN) {
		if (!same(l->in, l->first)) {
			l->st = ST_NEWPIN;
			return ACT_NONE;
		}
		for (int i = 0; i < 4; i++)
			l->rec.pin[i] = l->in[i];
		l->have = true;
		l->st = ST_MENU;
		l->sel = ROW_CHANNEL;
		return ACT_SAVE;
	}
	if (!same(l->in, l->rec.pin)) {
		if (++l->rec.fails >= TRIES)
			l->wait_ms = WAIT_MS;
		return ACT_WRONG;
	}
	l->st = ST_OPEN;
	if (!l->rec.fails)
		return ACT_NONE;
	l->rec.fails = 0;
	return ACT_SAVE;
}

static Act_t menu(Lock_t *l, LKey_t k)
{
	if (k == LK_UP || k == LK_DOWN)
		l->sel = (uint8_t)((l->sel + (k == LK_UP ? ROWS - 1 : 1)) % ROWS);
	else if (k == LK_EXIT)
		go(l, ST_OPEN);
	else if (k == LK_MENU)
		switch (l->sel) {
		case ROW_CHANNEL: go(l, ST_OPEN); break;
		case ROW_NIGHT:   l->rec.night ^= 1; return ACT_SAVE;
		case ROW_PIN:     go(l, ST_NEWPIN); break;
		case ROW_RADIO:   go(l, ST_LOCKED); return ACT_RADIO_MENU;
		default:          go(l, ST_LOCKED); break;
		}
	return ACT_NONE;
}

Act_t LOCK_Key(Lock_t *l, LKey_t k, int digit)
{
	l->idle_ms = 0;
	switch (l->st) {
	case ST_LOCKED:
		if (k == LK_MENU)
			go(l, ST_PIN);
		break;
	case ST_OPEN:
		if (k == LK_UP)
			return ACT_UP;
		if (k == LK_DOWN)
			return ACT_DOWN;
		if (k == LK_MENU) {
			go(l, ST_MENU);
			l->sel = ROW_CHANNEL;
		}
		break;
	case ST_MENU:
		return menu(l, k);
	default:   /* the three screens that take digits */
		if (k == LK_EXIT) {
			if (l->st == ST_PIN && l->in_n)
				l->in_n = 0;
			else
				go(l, l->st == ST_PIN ? ST_LOCKED : l->have ? ST_MENU : ST_NEWPIN);
		} else if (k == LK_DIGIT && !(l->st == ST_PIN && l->wait_ms)) {
			l->in[l->in_n++] = (uint8_t)digit;
			if (l->in_n == 4)
				return entered(l);
		}
	}
	return ACT_NONE;
}

Act_t LOCK_Tick(Lock_t *l, uint32_t ms)
{
	if (l->have && l->st != ST_LOCKED) {
		l->idle_ms += ms;
		if (l->idle_ms >= IDLE_MS)
			go(l, ST_LOCKED);
	}
	if (l->wait_ms) {
		l->wait_ms = l->wait_ms > ms ? l->wait_ms - ms : 0;
		if (!l->wait_ms) {
			l->rec.fails = 0;
			return ACT_SAVE;
		}
	}
	return ACT_NONE;
}
