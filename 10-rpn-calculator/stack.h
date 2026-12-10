#ifndef STACK_H
#define STACK_H

#include "token.h"
#include <stddef.h>

/* Динамический стек токенов: вершина — data[size - 1],
   data растёт через realloc ×2 при size == capacity. */
typedef struct
{
    Token *data;
    size_t size;
    size_t capacity;
} TokenStack;

/* Создаёт стек на initialCapacity токенов. 0 — успех.
   -1 — stack == NULL или initialCapacity == 0, -2 — переполнение size_t
   или отказ malloc. После отказа stackFree безопасен. */
CalcStatus stackInit(TokenStack *stack, size_t initialCapacity);

/* Кладёт копию *tok на вершину, при size == capacity растит массив ×2.
   0 — успех. -1 — stack == NULL, tok == NULL или capacity == 0,
   -2 — переполнение size_t или отказ realloc. */
CalcStatus stackPush(TokenStack *stack, const Token *tok);

/* Снимает вершину в *out и уменьшает size. 0 — успех.
   -1 — stack == NULL или out == NULL, -6 — стек пуст. */
CalcStatus stackPop(TokenStack *stack, Token *out);

/* Копирует вершину в *out без изменения size. 0 — успех.
   -1 — stack == NULL или out == NULL, -6 — стек пуст. */
CalcStatus stackPeek(const TokenStack *stack, Token *out);

/* 1 — пуст, 0 — есть элементы, -1 — stack == NULL. */
int stackIsEmpty(const TokenStack *stack);

/* Освобождает data и обнуляет size/capacity. 0 — успех, -1 — stack == NULL.
   Идемпотентна. */
CalcStatus stackFree(TokenStack *stack);

#endif
