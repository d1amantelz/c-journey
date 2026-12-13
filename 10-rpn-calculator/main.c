#include <stdio.h>
#include <string.h>

#include "rpn.h"

#define MAX_BUFFER_SIZE 512

static int getInt(void)
{
    int value = 0;
    int status = scanf("%d", &value);
    int c;

    while ((c = getchar()) != '\n' && c != EOF)
    {
    }

    if (status == EOF)
    {
        return 0;
    }

    if (status != 1)
    {
        return -1;
    }

    return value;
}

static void getString(char *str, int maxLen)
{
    int c;

    if (fgets(str, maxLen, stdin) == NULL)
    {
        str[0] = '\0';
        return;
    }

    if (strchr(str, '\n') == NULL)
    {
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }

    str[strcspn(str, "\n")] = '\0';
}

static const char *statusMessage(CalcStatus status)
{
    switch (status)
    {
    case CALC_OK:
        return "OK";
    case CALC_ERR_NULL:
        return "null pointer";
    case CALC_ERR_ALLOC:
        return "memory allocation failed";
    case CALC_ERR_SYNTAX:
        return "syntax error";
    case CALC_ERR_PAREN:
        return "mismatched parentheses";
    case CALC_ERR_DIV_ZERO:
        return "division by zero";
    case CALC_ERR_EMPTY:
        return "empty expression";
    default:
        return "unknown error";
    }
}

int main(void)
{
    printf("\n=== Expression Calculator ===\n");
    int choice = -1;

    while (choice != 0)
    {
        printf("\n1. Evaluate expression, 0. Exit\n>> ");
        choice = getInt();

        switch (choice)
        {
        case 0:
            printf("\nExiting...\n");
            break;
        case 1:
        {
            char expression[MAX_BUFFER_SIZE] = {0};
            double outResult = 0.0;

            printf("\nEnter expression (e.g. 12 * 3 - 5 + 10):\n>> ");
            getString(expression, MAX_BUFFER_SIZE);

            CalcStatus status = evalExpression(expression, &outResult);
            if (status == CALC_OK)
            {
                printf("\nResult: %.10g\n", outResult);
            }
            else
            {
                printf("\nError: %s\n", statusMessage(status));
            }
            break;
        }
        default:
            printf("\nInvalid input. Try again!\n");
            break;
        }
    }

    return 0;
}
