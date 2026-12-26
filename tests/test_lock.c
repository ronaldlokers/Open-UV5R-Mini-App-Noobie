#include <assert.h>
#include <stdio.h>
#include "lock.c"

static void type(Lock_t *l, const char *d) { while (*d) LOCK_Key(l, LK_DIGIT, *d++ - '0'); }
static const Rec_t R = { {1,2,3,4}, 5, 0, 0 };

static void unlock(Lock_t *l) { LOCK_Init(l, &R); LOCK_Key(l, LK_MENU, 0); type(l, "1234"); }

int main(void)
{
	Lock_t l;

	/* first start: typed twice, then open menu; mismatch starts over */
	LOCK_Init(&l, 0);  assert(l.st == ST_NEWPIN);
	type(&l, "1234");  assert(l.st == ST_AGAIN);
	type(&l, "1235");  assert(l.st == ST_NEWPIN && !l.have);
	type(&l, "1234"); type(&l, "1234"); assert(l.st == ST_MENU && l.have && l.rec.pin[3] == 4);

	/* locked ignores everything but MENU */
	LOCK_Init(&l, &R);
	assert(LOCK_Key(&l, LK_UP, 0) == ACT_NONE && l.st == ST_LOCKED);
	LOCK_Key(&l, LK_EXIT, 0); LOCK_Key(&l, LK_DIGIT, 1); assert(l.st == ST_LOCKED);
	LOCK_Key(&l, LK_MENU, 0); assert(l.st == ST_PIN);
	type(&l, "1234"); assert(l.st == ST_OPEN);
	assert(LOCK_Key(&l, LK_UP, 0) == ACT_UP && LOCK_Key(&l, LK_DOWN, 0) == ACT_DOWN);

	/* three wrong: wait, survives a restart, ends after 60 s */
	LOCK_Init(&l, &R); LOCK_Key(&l, LK_MENU, 0);
	type(&l, "0000"); type(&l, "0000"); type(&l, "0000");
	assert(l.wait_ms == 60000 && l.rec.fails == 3);
	type(&l, "1234"); assert(l.st == ST_PIN);
	Rec_t kept = l.rec; LOCK_Init(&l, &kept); assert(l.wait_ms == 60000);
	assert(LOCK_Tick(&l, 60000) == ACT_SAVE && l.wait_ms == 0 && l.rec.fails == 0);

	/* a right PIN after wrong ones forgets them, and that is saved */
	LOCK_Init(&l, &R); LOCK_Key(&l, LK_MENU, 0); type(&l, "0000"); assert(l.rec.fails == 1);
	LOCK_Key(&l, LK_DIGIT, 1); LOCK_Key(&l, LK_DIGIT, 2); LOCK_Key(&l, LK_DIGIT, 3);
	assert(LOCK_Key(&l, LK_DIGIT, 4) == ACT_SAVE && l.rec.fails == 0 && l.st == ST_OPEN);

	/* idle relocks at 60 s, not before; a key restarts the count */
	unlock(&l);
	LOCK_Tick(&l, 59999); LOCK_Key(&l, LK_UP, 0); LOCK_Tick(&l, 59999); assert(l.st == ST_OPEN);
	LOCK_Tick(&l, 1); assert(l.st == ST_LOCKED);

	/* first start never locks: there is no PIN to unlock with */
	LOCK_Init(&l, 0); LOCK_Tick(&l, 600000); assert(l.st == ST_NEWPIN);

	/* damaged record */
	Rec_t bad = R; bad.pin[0] = 200; LOCK_Init(&l, &bad); assert(l.st == ST_NEWPIN && !l.have);
	bad = R; bad.channel = 999; LOCK_Init(&l, &bad); assert(!l.have);
	bad = R; bad.night = 2; LOCK_Init(&l, &bad); assert(!l.have);

	/* menu rows */
	unlock(&l);
	LOCK_Key(&l, LK_MENU, 0); assert(l.st == ST_MENU && l.sel == ROW_CHANNEL);
	LOCK_Key(&l, LK_DOWN, 0); assert(LOCK_Key(&l, LK_MENU, 0) == ACT_SAVE && l.rec.night == 1 && l.st == ST_MENU);
	LOCK_Key(&l, LK_DOWN, 0); LOCK_Key(&l, LK_MENU, 0); assert(l.st == ST_NEWPIN);
	LOCK_Key(&l, LK_EXIT, 0); assert(l.st == ST_MENU && l.rec.pin[0] == 1);
	LOCK_Key(&l, LK_DOWN, 0); assert(LOCK_Key(&l, LK_MENU, 0) == ACT_RADIO_MENU && l.st == ST_LOCKED);

	unlock(&l); LOCK_Key(&l, LK_MENU, 0);
	LOCK_Key(&l, LK_UP, 0); assert(l.sel == ROW_LOCK);
	LOCK_Key(&l, LK_MENU, 0); assert(l.st == ST_LOCKED);
	unlock(&l); LOCK_Key(&l, LK_MENU, 0); LOCK_Key(&l, LK_MENU, 0); assert(l.st == ST_OPEN);

	/* EXIT on the PIN screen: typed digits first, then lock */
	LOCK_Init(&l, &R); LOCK_Key(&l, LK_MENU, 0); type(&l, "12");
	LOCK_Key(&l, LK_EXIT, 0); assert(l.st == ST_PIN && l.in_n == 0);
	LOCK_Key(&l, LK_EXIT, 0); assert(l.st == ST_LOCKED);

	puts("lock ok");
	return 0;
}
