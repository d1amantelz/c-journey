#include <stdint.h>
#include <stdlib.h>
#include "stack.h"

CalcStatus stackInit(TokenStack *stack, size_t initialCapacity)
{
    if (stack == NULL)
    {
        return CALC_ERR_NULL;
    }

    stack->data = NULL;
    stack->size = 0;
    stack->capacity = 0;

    if (initialCapacity == 0)
    {
        return CALC_ERR_NULL;
    }

    if (initialCapacity > SIZE_MAX / sizeof(Token))
    {
        return CALC_ERR_ALLOC;
    }

    stack->data = malloc(initialCapacity * sizeof(Token));

    if (stack->data == NULL)
    {
        return CALC_ERR_ALLOC;
    }

    stack->capacity = initialCapacity;
    return CALC_OK;
}

CalcStatus stackPush(TokenStack *stack, const Token *tok)
{
    if (stack == NULL || tok == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (stack->capacity == 0)
    {
        return CALC_ERR_NULL;
    }

    Token saved = *tok;

    if (stack->size == stack->capacity)
    {
        if (stack->capacity > SIZE_MAX / 2)
        {
            return CALC_ERR_ALLOC;
        }

        size_t newCapacity = stack->capacity * 2;

        if (newCapacity > SIZE_MAX / sizeof(Token))
        {
            return CALC_ERR_ALLOC;
        }

        Token *grown = realloc(stack->data, newCapacity * sizeof *stack->data);

        if (grown == NULL)
        {
            return CALC_ERR_ALLOC;
        }

        stack->data = grown;
        stack->capacity = newCapacity;
    }

    stack->data[stack->size] = saved;
    stack->size++;
    return CALC_OK;
}

CalcStatus stackPop(TokenStack *stack, Token *out)
{
    if (stack == NULL || out == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (stack->size == 0)
    {
        return CALC_ERR_EMPTY;
    }

    *out = stack->data[stack->size - 1];
    stack->size--;
    return CALC_OK;
}

CalcStatus stackPeek(const TokenStack *stack, Token *out)
{
    if (stack == NULL || out == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (stack->size == 0)
    {
        return CALC_ERR_EMPTY;
    }

    *out = stack->data[stack->size - 1];
    return CALC_OK;
}

int stackIsEmpty(const TokenStack *stack)
{
    if (stack == NULL)
    {
        return CALC_ERR_NULL;
    }

    return stack->size == 0;
}

CalcStatus stackFree(TokenStack *stack)
{
    if (stack == NULL)
    {
        return CALC_ERR_NULL;
    }

    free(stack->data);
    stack->data = NULL;
    stack->size = 0;
    stack->capacity = 0;
    return CALC_OK;
}
