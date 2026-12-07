#ifndef UTILS_H
#define UTILS_H

#define MAX_BUFFER_SIZE 64

/* Возвращает введённое число, 0 при EOF, -1 при нечисловом вводе. */
int getInt(void);

/* Читает строку не длиннее max_len - 1 символа, срезает '\n'. */
void getString(char str[], int max_len);

#endif
