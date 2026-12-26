// A channel name as one or two lines.
#include "text.h"

static void copy(char *to, const char *from, int n)   /* n characters at most, capitals */
{
	int i = 0;

	for (; i < n && i < NAME_MAX; i++)
		to[i] = from[i] >= 'a' && from[i] <= 'z' ? (char)(from[i] - 32) : from[i];
	to[i] = 0;
}

int TEXT_Lines(const char *name, int number, char out[2][NAME_MAX + 1])
{
	while (*name == ' ')
		name++;
	int n = 0;
	while (name[n])
		n++;
	while (n && name[n - 1] == ' ')
		n--;

	if (!n) {
		char ch[] = "CH 000";
		for (int i = 5; i > 2; i--, number /= 10)
			ch[i] = (char)('0' + number % 10);
		copy(out[0], ch, 6);
		return 1;
	}

	int cut = -1;   /* the space closest to the middle */
	for (int i = 0, best = 2 * n; i < n; i++) {
		int off = 2 * i + 1 - n;
		if (off < 0)
			off = -off;
		if (name[i] == ' ' && off < best)
			best = off, cut = i;
	}
	if (cut < 0) {
		copy(out[0], name, n);
		return 1;
	}
	int a = cut, b = cut + 1;
	while (name[a - 1] == ' ')
		a--;
	while (name[b] == ' ')
		b++;
	copy(out[0], name, a);
	copy(out[1], name + b, n - b);
	return 2;
}
