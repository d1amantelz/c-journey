#ifndef LEXER_H
#define LEXER_H

#include "token.h"

/* Разбирает выражение expr и заполняет предварительно инициализированный
   outTokens (сбрасывает outTokens->size = 0). 0 — успех.
   -1 — expr/outTokens == NULL или outTokens->capacity == 0, -6 — пустая
   строка или только пробелы, -3 — недопустимый символ или нарушение
   последовательности операндов/операторов, -4 — несогласованные скобки,
   -2 — отказ памяти при добавлении токена. */
CalcStatus lexExpression(const char *expr, TokenList *outTokens);

#endif
