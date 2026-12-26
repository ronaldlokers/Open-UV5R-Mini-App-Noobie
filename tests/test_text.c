#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "text.c"

int main(void)
{
	char o[2][NAME_MAX + 1];

	assert(TEXT_Lines("First Aid", 1, o) == 2 && !strcmp(o[0], "FIRST") && !strcmp(o[1], "AID"));
	assert(TEXT_Lines("FIRSTAIDPOST", 1, o) == 1 && !strcmp(o[0], "FIRSTAIDPOST"));
	assert(TEXT_Lines("GATE 2 NORTH", 1, o) == 2 && !strcmp(o[0], "GATE 2") && !strcmp(o[1], "NORTH"));
	assert(TEXT_Lines("  EVENT  ", 1, o) == 1 && !strcmp(o[0], "EVENT"));
	assert(TEXT_Lines("", 7, o) == 1 && !strcmp(o[0], "CH 007"));
	assert(TEXT_Lines("   ", 999, o) == 1 && !strcmp(o[0], "CH 999"));
	assert(TEXT_Lines("ABCDEFGHIJKLMNOPQRS", 1, o) == 1 && strlen(o[0]) == 16);
	assert(TEXT_Lines("ABCDEFGHIJ KLMNOPQRSTU", 1, o) == 2 && !strcmp(o[1], "KLMNOPQRSTU"));

	puts("text ok");
	return 0;
}
