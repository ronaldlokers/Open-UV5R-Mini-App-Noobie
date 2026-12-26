#ifndef TEXT_H
#define TEXT_H

#define NAME_MAX 16
/* A channel's name as 1 or 2 lines of capitals; name "": "CH 007" from number (1-based). Returns the lines. */
int TEXT_Lines(const char *name, int number, char out[2][NAME_MAX + 1]);

#endif
