#ifndef METER_H
#define METER_H

#include <stdint.h>

#define HIST 32
typedef struct { uint8_t h[HIST]; uint8_t at; } Hist_t;   /* the loudness graph; at: the oldest */

int  METER_Bars(int dbm);                                  /* 0..5 */
int  METER_Height(int raw, int floor, int ceil, int max);  /* clamped 0..max */
void METER_Push(Hist_t *h, int height);
int  METER_At(const Hist_t *h, int i);                     /* 0 oldest, HIST-1 newest */

#endif
