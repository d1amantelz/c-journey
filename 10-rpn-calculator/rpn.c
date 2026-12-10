#include "rpn.h"

/* TODO: каркас. Реализовать по контракту rpn.h. */
CalcStatus infixToRpn(const TokenList *infix, TokenList *outRpn)
{
    (void)infix;
    (void)outRpn;
    return CALC_ERR_NULL;
}

CalcStatus evalRpn(const TokenList *rpn, double *outResult)
{
    (void)rpn;
    (void)outResult;
    return CALC_ERR_NULL;
}

CalcStatus evalExpression(const char *expr, double *outResult)
{
    (void)expr;
    (void)outResult;
    return CALC_ERR_NULL;
}
