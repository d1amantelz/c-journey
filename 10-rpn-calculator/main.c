#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "lexer.h"
#include "rpn.h"

#define LINE_BUFFER_SIZE 512
#define INITIAL_TOKEN_CAPACITY 8

/* Sandbox for the calculator pipeline: every stage prints its own status
   code, so a broken stage is visible before the next one runs. */

static const char *statusName(CalcStatus status)
{
    switch (status)
    {
        case CALC_OK:
            return "CALC_OK";
        case CALC_ERR_NULL:
            return "CALC_ERR_NULL";
        case CALC_ERR_ALLOC:
            return "CALC_ERR_ALLOC";
        case CALC_ERR_SYNTAX:
            return "CALC_ERR_SYNTAX";
        case CALC_ERR_PAREN:
            return "CALC_ERR_PAREN";
        case CALC_ERR_DIV_ZERO:
            return "CALC_ERR_DIV_ZERO";
        case CALC_ERR_EMPTY:
            return "CALC_ERR_EMPTY";
    }

    return "UNKNOWN_STATUS";
}

static const char *statusHint(CalcStatus status)
{
    switch (status)
    {
        case CALC_OK:
            return "ok";
        case CALC_ERR_NULL:
            return "internal error: NULL argument or zero capacity";
        case CALC_ERR_ALLOC:
            return "memory allocation failed";
        case CALC_ERR_SYNTAX:
            return "syntax error: unexpected symbol or operand/operator order";
        case CALC_ERR_PAREN:
            return "unbalanced parentheses";
        case CALC_ERR_DIV_ZERO:
            return "division by zero";
        case CALC_ERR_EMPTY:
            return "empty expression";
    }

    return "unknown status code";
}

static const char *typeName(TokenType type)
{
    switch (type)
    {
        case TOK_NUMBER:
            return "NUMBER";
        case TOK_OP:
            return "OP";
        case TOK_LPAREN:
            return "LPAREN";
        case TOK_RPAREN:
            return "RPAREN";
    }

    return "UNKNOWN_TYPE";
}

static void printTokenTable(const TokenList *list)
{
    static const char kOpChars[] = {'+', '-', '*', '/'};

    printf("        %-5s %-7s %s\n", "index", "type", "value");

    for (size_t i = 0; i < list->size; i++)
    {
        const Token *token = &list->data[i];

        if (token->type == TOK_NUMBER)
        {
            printf("        %-5zu %-7s %.6g\n", i, typeName(token->type), token->number);
        }
        else if (token->type == TOK_OP)
        {
            printf("        %-5zu %-7s %c\n", i, typeName(token->type), kOpChars[token->op]);
        }
        else
        {
            printf("        %-5zu %s\n", i, typeName(token->type));
        }
    }
}

static void runPipeline(const char *expr)
{
    TokenList tokens;
    TokenList rpn;

    printf("  expression: %s\n", expr);

    if (tokenListInit(&tokens, INITIAL_TOKEN_CAPACITY) != CALC_OK ||
        tokenListInit(&rpn, INITIAL_TOKEN_CAPACITY) != CALC_OK)
    {
        printf("  tokenListInit -> %s (%s)\n", statusName(CALC_ERR_ALLOC), statusHint(CALC_ERR_ALLOC));
        tokenListFree(&tokens);
        tokenListFree(&rpn);
        return;
    }

    CalcStatus status = lexExpression(expr, &tokens);
    printf("  [1/3] lexExpression -> %s (%s)\n", statusName(status), statusHint(status));

    if (status == CALC_OK)
    {
        printf("        tokens: %zu, capacity: %zu\n", tokens.size, tokens.capacity);
        printTokenTable(&tokens);
    }

    if (status == CALC_OK)
    {
        status = infixToRpn(&tokens, &rpn);
        printf("  [2/3] infixToRpn    -> %s (%s)\n", statusName(status), statusHint(status));

        if (status == CALC_OK)
        {
            printf("        tokens: %zu, capacity: %zu\n", rpn.size, rpn.capacity);
            printf("        RPN: ");
            tokenListPrint(&rpn);
        }
    }

    if (status == CALC_OK)
    {
        double result = 0.0;
        status = evalRpn(&rpn, &result);
        printf("  [3/3] evalRpn       -> %s (%s)\n", statusName(status), statusHint(status));

        if (status == CALC_OK)
        {
            printf("        result: %.6g\n", result);
        }
    }

    if (status != CALC_OK)
    {
        printf("        pipeline stopped, result not computed\n");
    }

    tokenListFree(&tokens);
    tokenListFree(&rpn);
}

static const char *skipSpaces(const char *text)
{
    while (*text != '\0' && isspace((unsigned char)*text))
    {
        text++;
    }

    return text;
}

/* Reads one line; returns false on EOF with nothing read. Overlong input is
   drained and reported instead of being parsed in two halves. */
static bool readLine(char *buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL)
    {
        return false;
    }

    size_t length = strlen(buffer);

    if (length > 0 && buffer[length - 1] == '\n')
    {
        buffer[length - 1] = '\0';

        if (length > 1 && buffer[length - 2] == '\r')
        {
            buffer[length - 2] = '\0';
        }

        return true;
    }

    int next = getchar();

    if (next == EOF)
    {
        return true;
    }

    while (next != '\n' && next != EOF)
    {
        next = getchar();
    }

    buffer[0] = '\0';
    printf("  input is too long (limit %d characters)\n", (int)(size - 1));
    return true;
}

int main(void)
{
    char line[LINE_BUFFER_SIZE];

    printf("RPN calculator sandbox\n");
    printf("Pipeline: lexExpression -> infixToRpn -> evalRpn, with status codes.\n");
    printf("Commands: exit, quit or Ctrl+D to leave.\n");
    printf("Examples: 2 + 3 * 4 | (12 - 4.5) / (1 + 1) * 3 | 1/0 | .5 + .5\n\n");

    while (true)
    {
        printf("expr> ");

        if (!readLine(line, sizeof line))
        {
            printf("\n");
            break;
        }

        const char *command = skipSpaces(line);

        if (*command == '\0')
        {
            continue;
        }

        if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0)
        {
            break;
        }

        runPipeline(command);
    }

    return 0;
}
