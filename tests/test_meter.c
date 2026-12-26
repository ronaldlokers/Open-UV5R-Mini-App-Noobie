#include <assert.h>
#include <stdio.h>
#include "meter.c"

int main(void)
{
	assert(METER_Bars(-130) == 0 && METER_Bars(-121) == 1 && METER_Bars(-98) == 2 && METER_Bars(-73) == 5 && METER_Bars(0) == 5);
	assert(METER_Height(5, 10, 110, 32) == 0 && METER_Height(60, 10, 110, 32) == 16 && METER_Height(999, 10, 110, 32) == 32);
	assert(METER_Height(50, 10, 10, 32) == 0);

	Hist_t h = { 0 };
	for (int i = 1; i <= HIST + 2; i++)
		METER_Push(&h, i);
	assert(METER_At(&h, 0) == 3 && METER_At(&h, HIST - 1) == HIST + 2);

	puts("meter ok");
	return 0;
}
