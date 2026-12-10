#ifndef RPN_H
#define RPN_H

#include "token.h"

/* Переводит инфиксный список infix в постфиксный outRpn (outRpn->size = 0).
   0 — успех. -1 — infix/outRpn == NULL, -6 — infix->size == 0,
   -4 — несогласованные скобки, -3 — нарушение грамматики (например,
   недостаточно операндов при сбросе стека), -2 — отказ памяти.
   Локальный стек операторов освобождается перед любым return. */
CalcStatus infixToRpn(const TokenList *infix, TokenList *outRpn);

/* Вычисляет RPN-список rpn и пишет результат в *outResult. 0 — успех.
   -1 — rpn/outResult == NULL, -6 — rpn->size == 0,
   -3 — недостаточно операндов или в стеке осталось != 1 числа,
   -5 — деление на ноль (rhs == 0.0), -2 — отказ памяти.
   Локальный стек чисел освобождается перед любым return. */
CalcStatus evalRpn(const TokenList *rpn, double *outResult);

/* Сквозная обёртка lexExpression -> infixToRpn -> evalRpn.
   0 — успех, иначе первый возникший код ошибки. Все временные
   списки освобождаются гарантированно. */
CalcStatus evalExpression(const char *expr, double *outResult);

#endif
