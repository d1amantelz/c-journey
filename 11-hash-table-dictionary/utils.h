#ifndef UTILS_H
#define UTILS_H

/* Размер линейного буфера ввода (клавиатура, строка текста, путь к файлу). */
#define MAX_BUFFER_SIZE 256

/* Читает строку целиком, возвращает число; 0 при EOF, -1 при нечисловом вводе. */
int getInt(void);

/* Читает строку не длиннее maxSize - 1 символа, срезает '\n', чистит хвост строки. */
void getString(char *str, int maxSize);

#endif
