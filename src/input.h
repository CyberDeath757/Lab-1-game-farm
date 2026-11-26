#ifndef INPUT_H
#define INPUT_H
#include "common.h"

/* Ввод, файлы, строки */
int read_text(char *text, int size);
int read_number(const char *prompt, int *number);
int read_number_in_range(const char *prompt, int *number, int min, int max);
void load_items(void);

#endif
