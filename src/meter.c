// Signal bars and the loudness graph.
#include "meter.h"

int METER_Bars(int dbm)
{
	int n = 0;

	while (n < 5 && dbm >= -121 + 12 * n)
		n++;
	return n;
}

int METER_Height(int raw, int floor, int ceil, int max)
{
	if (ceil <= floor || raw <= floor)
		return 0;
	return raw >= ceil ? max : (raw - floor) * max / (ceil - floor);
}

void METER_Push(Hist_t *h, int height)
{
	h->h[h->at] = (uint8_t)height;
	h->at = (uint8_t)((h->at + 1) % HIST);
}

int METER_At(const Hist_t *h, int i)
{
	return h->h[(h->at + i) % HIST];
}
