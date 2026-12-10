#ifndef TOKEN_H
#define TOKEN_H

#include <stddef.h>

/* Коды возврата всех операций калькулятора: 0 — успех, отрицательные — ошибка. */
typedef enum
{
    CALC_OK = 0,
    CALC_ERR_NULL = -1,
    CALC_ERR_ALLOC = -2,
    CALC_ERR_SYNTAX = -3,
    CALC_ERR_PAREN = -4,
    CALC_ERR_DIV_ZERO = -5,
    CALC_ERR_EMPTY = -6
} CalcStatus;

typedef enum
{
    TOK_NUMBER = 0,
    TOK_OP,
    TOK_LPAREN,
    TOK_RPAREN
} TokenType;

typedef enum
{
    OP_ADD = 0,
    OP_SUB,
    OP_MUL,
    OP_DIV
} OpType;

typedef struct
{
    double number;
    TokenType type;
    OpType op;
} Token;

/* Плоский динамический список токенов: data растёт через realloc ×2,
   size — текущее количество, capacity — выделенная ёмкость. */
typedef struct
{
    Token *data;
    size_t size;
    size_t capacity;
} TokenList;

/* Создаёт список на initialCapacity токенов. 0 — успех.
   -1 — list == NULL или initialCapacity == 0, -2 — переполнение size_t
   или отказ malloc. После отказа tokenListFree безопасен. */
CalcStatus tokenListInit(TokenList *list, size_t initialCapacity);

/* Копирует *tok в конец списка, при size == capacity растит массив ×2.
   0 — успех. -1 — list == NULL, tok == NULL или capacity == 0,
   -2 — переполнение size_t или отказ realloc. */
CalcStatus tokenListPush(TokenList *list, const Token *tok);

/* Печатает токены чере'з пробел с завершающим \n'. 0 — успех, -1 — list == NULL. */
CalcStatus tokenListPrint(const TokenList *list);

/* Освобождает data и обнуляет size/capacity. 0 — успех, -1 — list == NULL.
   Идемпотентна. */
CalcStatus tokenListFree(TokenList *list);

#endif
