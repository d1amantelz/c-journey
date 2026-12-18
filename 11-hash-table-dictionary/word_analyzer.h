#ifndef WORD_ANALYZER_H
#define WORD_ANALYZER_H

#include <stddef.h>

#include "hash_table.h"

/* Максимальная длина слова при токенизации, включая '\0'. */
#define WA_MAX_WORD_LEN 64

/* Индексирует строку: alnum-последовательности в нижнем регистре, обрезка до 63. 0 / -1. */
int waIndexText(HashTable *ht, const char *text);

/* Индексирует текстовый файл посимвольно через fgetc. 0 / -1 (NULL, fopen). */
int waIndexFile(HashTable *ht, const char *filepath);

/* Печатает до topN слов по убыванию count (при равенстве — по возрастанию ключа). 0 / -1. */
int waPrintTopWords(const HashTable *ht, size_t topN);

#endif
