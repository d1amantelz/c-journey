#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "token.h"

CalcStatus tokenListInit(TokenList *list, size_t initialCapacity)
{
    if (list == NULL)
    {
        return CALC_ERR_NULL;
    }

    list->data = NULL;
    list->size = 0;
    list->capacity = 0;

    if (initialCapacity == 0)
    {
        return CALC_ERR_NULL;
    }

    if (initialCapacity > SIZE_MAX / sizeof(Token))
    {
        return CALC_ERR_ALLOC;
    }

    list->data = malloc(initialCapacity * sizeof(Token));

    if (list->data == NULL)
    {
        return CALC_ERR_ALLOC;
    }

    list->capacity = initialCapacity;
    return CALC_OK;
}

CalcStatus tokenListPush(TokenList *list, const Token *tok)
{
    if (list == NULL || tok == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (list->capacity == 0)
    {
        return CALC_ERR_NULL;
    }

    Token saved = *tok;

    if (list->size == list->capacity)
    {
        if (list->capacity > SIZE_MAX / 2)
        {
            return CALC_ERR_ALLOC;
        }

        size_t newCapacity = list->capacity * 2;

        if (newCapacity > SIZE_MAX / sizeof(Token))
        {
            return CALC_ERR_ALLOC;
        }

        Token *grown = realloc(list->data, newCapacity * sizeof *list->data);

        if (grown == NULL)
        {
            return CALC_ERR_ALLOC;
        }

        list->data = grown;
        list->capacity = newCapacity;
    }

    list->data[list->size] = saved;
    list->size++;
    return CALC_OK;
}

CalcStatus tokenListPrint(const TokenList *list)
{
    if (list == NULL)
    {
        return CALC_ERR_NULL;
    }

    static const char ops[] = {'+', '-', '*', '/'};

    for (size_t i = 0; i < list->size; i++)
    {
        const Token *current = &list->data[i];

        if (current->type == TOK_OP)
        {
            printf("%c ", ops[current->op]);
        }
        else if (current->type == TOK_LPAREN)
        {
            printf("( ");
        }
        else if (current->type == TOK_RPAREN)
        {
            printf(") ");
        }
        else
        {
            printf("%.6g ", current->number);
        }
    }

    printf("\n");
    return CALC_OK;
}

CalcStatus tokenListFree(TokenList *list)
{
    if (list == NULL)
    {
        return CALC_ERR_NULL;
    }

    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
    return CALC_OK;
}
