#include <stdbool.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>
#include <ctype.h>
#include "lexer.h"

static bool isOnlySpaces(const char *str)
{
    while (*str != '\0')
    {
        if (!isspace((unsigned char)*str))
        {
            return false;
        }
        str++;
    }

    return true;
}

CalcStatus lexExpression(const char *expr, TokenList *outTokens)
{
    if (expr == NULL || outTokens == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (outTokens->capacity == 0)
    {
        return CALC_ERR_NULL;
    }

    outTokens->size = 0;

    if (isOnlySpaces(expr))
    {
        return CALC_ERR_EMPTY;
    }

    int bal = 0;
    int exp = 1;

    while (*expr != '\0')
    {
        Token tok;
        tok.number = 0.0;
        tok.op = OP_ADD;

        if (isdigit((unsigned char)*expr) || *expr == '.')
        {
            if (exp == 0)
            {
                return CALC_ERR_SYNTAX;
            }

            char *end;
            errno = 0;
            double result = strtod(expr, &end);

            if (errno == ERANGE || !isfinite(result))
            {
                return CALC_ERR_SYNTAX;
            }

            if (expr == end)
            {
                return CALC_ERR_SYNTAX;
            }

            int dots = 0;
            for (const char *p = expr; p < end; p++)
            {
                if (*p == '.')
                {
                    dots++;
                    if (dots > 1)
                    {
                        return CALC_ERR_SYNTAX;
                    }
                }
                else if (!isdigit((unsigned char)*p))
                {
                    return CALC_ERR_SYNTAX;
                }
            }

            tok.number = result;
            tok.type = TOK_NUMBER;
            expr = end;
            exp = 0;
        }
        else if (*expr == '(')
        {
            if (exp == 0)
            {
                return CALC_ERR_SYNTAX;
            }

            tok.type = TOK_LPAREN;
            bal++;
            expr++;
        }
        else if (*expr == '+' || *expr == '-' || *expr == '*' || *expr == '/')
        {
            if (exp == 1)
            {
                return CALC_ERR_SYNTAX;
            }

            tok.type = TOK_OP;

            switch (*expr)
            {
            case '+':
                tok.op = OP_ADD;
                break;
            case '-':
                tok.op = OP_SUB;
                break;
            case '*':
                tok.op = OP_MUL;
                break;
            case '/':
                tok.op = OP_DIV;
                break;
            default:
                return CALC_ERR_SYNTAX;
            }

            exp = 1;
            expr++;
        }
        else if (*expr == ')')
        {
            if (exp == 1)
            {
                return CALC_ERR_SYNTAX;
            }

            if (bal == 0)
            {
                return CALC_ERR_PAREN;
            }

            tok.type = TOK_RPAREN;
            bal--;
            expr++;
        }
        else if (isspace((unsigned char)*expr))
        {
            expr++;
            continue;
        }
        else
        {
            return CALC_ERR_SYNTAX;
        }

        if (tokenListPush(outTokens, &tok) < 0)
        {
            return CALC_ERR_ALLOC;
        }
    }

    if (bal != 0)
    {
        return CALC_ERR_PAREN;
    }

    if (exp == 1)
    {
        return CALC_ERR_SYNTAX;
    }

    return CALC_OK;
}
