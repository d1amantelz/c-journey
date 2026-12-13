#include <stdbool.h>
#include "rpn.h"
#include "stack.h"
#include "lexer.h"

#define MIN_INITIAL_CAPACITY 10

static int opPrecedence(OpType op)
{
    if (op == OP_ADD || op == OP_SUB)
    {
        return 1;
    }
    else
    {
        return 2;
    }
}

CalcStatus infixToRpn(const TokenList *infix, TokenList *outRpn)
{
    if (infix == NULL || outRpn == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (outRpn->capacity == 0)
    {
        return CALC_ERR_NULL;
    }

    outRpn->size = 0;

    if (infix->size == 0)
    {
        return CALC_ERR_EMPTY;
    }

    TokenStack tokStack;
    CalcStatus result;
    size_t stackCap = infix->capacity;

    if (stackInit(&tokStack, stackCap) < 0)
    {
        result = CALC_ERR_ALLOC;
        goto cleanup;
    }

    int exp = 1;
    int bal = 0;

    for (size_t idx = 0; idx < infix->size; idx++)
    {
        Token current = infix->data[idx];
        Token new = {0};

        if (current.type == TOK_NUMBER && exp == 1)
        {
            exp = 0;
            new.number = current.number;
            new.type = TOK_NUMBER;

            if (tokenListPush(outRpn, &new) < 0)
            {
                result = CALC_ERR_ALLOC;
                goto cleanup;
            }
        }
        else if (current.type == TOK_LPAREN)
        {
            if (exp != 1)
            {
                result = CALC_ERR_SYNTAX;
                goto cleanup;
            }

            new.type = TOK_LPAREN;

            if (stackPush(&tokStack, &new) < 0)
            {
                result = CALC_ERR_ALLOC;
                goto cleanup;
            }

            bal++;
        }
        else if (current.type == TOK_RPAREN)
        {
            if (exp != 0)
            {
                result = CALC_ERR_SYNTAX;
                goto cleanup;
            }

            if (bal <= 0)
            {
                result = CALC_ERR_PAREN;
                goto cleanup;
            }

            Token top;

            while (true)
            {
                if (stackPop(&tokStack, &top) < 0)
                {
                    result = CALC_ERR_PAREN;
                    goto cleanup;
                }

                if (top.type == TOK_LPAREN)
                {
                    break;
                }
                else if (top.type == TOK_OP)
                {
                    if (tokenListPush(outRpn, &top) < 0)
                    {
                        result = CALC_ERR_ALLOC;
                        goto cleanup;
                    }
                }
            }

            bal--;
        }
        else if (current.type == TOK_OP)
        {
            if (exp != 0)
            {
                result = CALC_ERR_SYNTAX;
                goto cleanup;
            }

            Token top;

            while (stackPeek(&tokStack, &top) == 0 && top.type == TOK_OP)
            {
                if (opPrecedence(top.op) >= opPrecedence(current.op))
                {
                    if (tokenListPush(outRpn, &top) < 0)
                    {
                        result = CALC_ERR_ALLOC;
                        goto cleanup;
                    }

                    if (stackPop(&tokStack, &top) < 0)
                    {
                        result = CALC_ERR_SYNTAX;
                        goto cleanup;
                    }
                }
                else
                {
                    break;
                }
            }

            new.op = current.op;
            new.type = current.type;

            if (stackPush(&tokStack, &new) < 0)
            {
                result = CALC_ERR_ALLOC;
                goto cleanup;
            }

            exp = 1;
        }
        else
        {
            result = CALC_ERR_SYNTAX;
            goto cleanup;
        }
    }

    Token remains;

    while (stackPop(&tokStack, &remains) == 0)
    {
        if (remains.type == TOK_LPAREN)
        {
            result = CALC_ERR_PAREN;
            goto cleanup;
        }

        if (tokenListPush(outRpn, &remains) < 0)
        {
            result = CALC_ERR_ALLOC;
            goto cleanup;
        }
    }

    if (exp > 0)
    {
        result = CALC_ERR_SYNTAX;
        goto cleanup;
    }

    result = CALC_OK;

cleanup:
    stackFree(&tokStack);
    return result;
}

CalcStatus evalRpn(const TokenList *rpn, double *outResult)
{
    if (rpn == NULL || outResult == NULL)
    {
        return CALC_ERR_NULL;
    }

    if (rpn->size == 0)
    {
        return CALC_ERR_EMPTY;
    }

    TokenStack tokStack = {0};
    size_t stackCap = rpn->capacity;
    CalcStatus status = CALC_OK;

    if (stackInit(&tokStack, stackCap) < 0)
    {
        status = CALC_ERR_ALLOC;
        goto cleanup;
    }

    for (size_t idx = 0; idx < rpn->size; idx++)
    {
        Token current = rpn->data[idx];

        if (current.type == TOK_NUMBER)
        {
            if (stackPush(&tokStack, &current) < 0)
            {
                status = CALC_ERR_ALLOC;
                goto cleanup;
            }
        }
        else if (current.type == TOK_OP)
        {
            Token lhs = {0};
            Token rhs = {0};
            Token new = {0, TOK_OP, OP_ADD};

            if (stackPop(&tokStack, &rhs) < 0 || stackPop(&tokStack, &lhs) < 0)
            {
                status = CALC_ERR_SYNTAX;
                goto cleanup;
            }

            new.type = TOK_NUMBER;

            switch (current.op)
            {
            case OP_ADD:
                new.number = lhs.number + rhs.number;
                break;
            case OP_SUB:
                new.number = lhs.number - rhs.number;
                break;
            case OP_MUL:
                new.number = lhs.number * rhs.number;
                break;
            case OP_DIV:
                if (rhs.number == 0.0)
                {
                    status = CALC_ERR_DIV_ZERO;
                    goto cleanup;
                }

                new.number = lhs.number / rhs.number;
                break;
            default:
                status = CALC_ERR_SYNTAX;
                goto cleanup;
            }

            if (stackPush(&tokStack, &new) < 0)
            {
                status = CALC_ERR_ALLOC;
                goto cleanup;
            }
        }
        else
        {
            status = CALC_ERR_SYNTAX;
            goto cleanup;
        }
    }

    Token finalTok;
    if (stackPop(&tokStack, &finalTok) < 0 || !stackIsEmpty(&tokStack))
    {
        status = CALC_ERR_SYNTAX;
        goto cleanup;
    }

    *outResult = finalTok.number;

cleanup:
    stackFree(&tokStack);
    return status;
}

CalcStatus evalExpression(const char *expr, double *outResult)
{
    if (expr == NULL || outResult == NULL)
    {
        return CALC_ERR_NULL;
    }

    TokenList infix = {0};
    TokenList rpn = {0};
    CalcStatus result;

    result = tokenListInit(&infix, MIN_INITIAL_CAPACITY);

    if (result < 0)
    {
        goto cleanup;
    }

    result = tokenListInit(&rpn, MIN_INITIAL_CAPACITY);

    if (result < 0)
    {
        goto cleanup;
    }

    result = lexExpression(expr, &infix);

    if (result < 0)
    {
        goto cleanup;
    }

    result = infixToRpn(&infix, &rpn);

    if (result < 0)
    {
        goto cleanup;
    }

    result = evalRpn(&rpn, outResult);

    if (result < 0)
    {
        goto cleanup;
    }

    result = CALC_OK;
    goto cleanup;

cleanup:
    tokenListFree(&infix);
    tokenListFree(&rpn);
    return result;
}
