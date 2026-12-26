#ifndef LOCK_H
#define LOCK_H

#include <stdbool.h>
#include <stdint.h>

typedef struct { uint8_t pin[4]; uint16_t channel; uint8_t night, fails; } Rec_t;
typedef enum { ST_NEWPIN, ST_AGAIN, ST_LOCKED, ST_PIN, ST_OPEN, ST_MENU } State_t;
typedef enum { LK_DIGIT, LK_MENU, LK_EXIT, LK_UP, LK_DOWN } LKey_t;
typedef enum { ACT_NONE, ACT_SAVE, ACT_UP, ACT_DOWN, ACT_RADIO_MENU, ACT_WRONG } Act_t;
enum { ROW_CHANNEL, ROW_NIGHT, ROW_PIN, ROW_RADIO, ROW_LOCK, ROWS };
typedef struct {
	Rec_t    rec;
	State_t  st;
	bool     have;                       /* a PIN is set */
	uint8_t  in[4], in_n, first[4], sel; /* typed digits, the new PIN's first typing, menu row */
	uint32_t idle_ms, wait_ms;           /* since the last key; left of the wrong-PIN wait */
} Lock_t;

void  LOCK_Init(Lock_t *l, const Rec_t *saved);   /* NULL or invalid: first start */
Act_t LOCK_Key(Lock_t *l, LKey_t k, int digit);
Act_t LOCK_Tick(Lock_t *l, uint32_t ms);          /* ACT_SAVE when a wait ends */

#endif
