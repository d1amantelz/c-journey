#include <stdalign.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lexer.h"
#include "rpn.h"
#include "token.h"

/* Colored blocks: token -> lexer -> rpn -> eval.
   Run one block by name, or every enabled block without arguments.

   Flip a switch to 1 only when its module stops being a stub: a disabled
   block is skipped in the full run and reports a note when requested alone. */

#define ENABLE_TOKEN_BLOCK 1
#define ENABLE_LEXER_BLOCK 1
#define ENABLE_RPN_BLOCK 1
#define ENABLE_EVAL_BLOCK 1

#define ANSI_RESET "\x1b[0m"
#define ANSI_GREEN "\x1b[32m"
#define ANSI_RED "\x1b[31m"
#define ANSI_YELLOW "\x1b[33m"
#define ANSI_CYAN "\x1b[36m"

#define TEXT_BUFFER_SIZE 256
#define MAX_BLOCK_COUNT 4

/* Token shorthands: field order is fixed by the spec, values stay explicit. */
#define TOKEN_NUMBER(value) {.number = (value), .type = TOK_NUMBER, .op = OP_ADD}
#define TOKEN_OP(code) {.number = 0.0, .type = TOK_OP, .op = (code)}
#define TOKEN_LPAREN {.number = 0.0, .type = TOK_LPAREN, .op = OP_ADD}
#define TOKEN_RPAREN {.number = 0.0, .type = TOK_RPAREN, .op = OP_ADD}

static int gPassed = 0;
static int gFailed = 0;
static const char *gSkipped[MAX_BLOCK_COUNT];
static int gSkippedCount = 0;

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

static void passLine(const char *what)
{
    gPassed++;
    printf(ANSI_GREEN "[PASS]" ANSI_RESET " %s\n", what);
}

static void failLine(const char *what, const char *expected, const char *actual)
{
    gFailed++;
    printf(ANSI_RED "[FAIL]" ANSI_RESET " %s\n", what);
    printf(ANSI_YELLOW "       expected: %s\n       actual:   %s\n" ANSI_RESET, expected, actual);
}

static void blockHeader(const char *title)
{
    printf("\n" ANSI_CYAN "=== %s ===" ANSI_RESET "\n", title);
}

static void blockSummary(const char *title, int passMark, int failMark)
{
    int passed = gPassed - passMark;
    int failed = gFailed - failMark;

    if (failed == 0)
    {
        printf(ANSI_GREEN "--- %s: %d/%d checks passed" ANSI_RESET "\n", title, passed, passed);
        return;
    }

    printf(ANSI_RED "--- %s: %d passed, %d failed" ANSI_RESET "\n", title, passed, failed);
}

static void skipBlock(const char *name)
{
    if (gSkippedCount < MAX_BLOCK_COUNT)
    {
        gSkipped[gSkippedCount++] = name;
    }
}

static void checkStatus(const char *what, CalcStatus expected, CalcStatus actual)
{
    if (expected == actual)
    {
        passLine(what);
        return;
    }

    failLine(what, statusName(expected), statusName(actual));
}

static void checkLong(const char *what, long expected, long actual)
{
    if (expected == actual)
    {
        passLine(what);
        return;
    }

    char expectedText[32];
    char actualText[32];

    snprintf(expectedText, sizeof expectedText, "%ld", expected);
    snprintf(actualText, sizeof actualText, "%ld", actual);
    failLine(what, expectedText, actualText);
}

static void checkDouble(const char *what, double expected, double actual)
{
    double diff = expected - actual;

    if (diff < 0.0)
    {
        diff = -diff;
    }

    if (diff < 1e-9)
    {
        passLine(what);
        return;
    }

    char expectedText[32];
    char actualText[32];

    snprintf(expectedText, sizeof expectedText, "%.10g", expected);
    snprintf(actualText, sizeof actualText, "%.10g", actual);
    failLine(what, expectedText, actualText);
}

static void checkText(const char *what, const char *expected, const char *actual)
{
    if (strcmp(expected, actual) == 0)
    {
        passLine(what);
        return;
    }

    failLine(what, expected, actual);
}

static void checkBool(const char *what, bool expected, bool actual)
{
    if (expected == actual)
    {
        passLine(what);
        return;
    }

    failLine(what, expected ? "true" : "false", actual ? "true" : "false");
}

/* Renders a token list into plain text, so expectations never depend on stdout. */
static void listText(const TokenList *list, char *buffer, size_t size)
{
    static const char kOpChars[] = {'+', '-', '*', '/'};

    if (size == 0)
    {
        return;
    }

    buffer[0] = '\0';
    size_t used = 0;

    for (size_t i = 0; i < list->size; i++)
    {
        const Token *token = &list->data[i];
        char item[32];

        if (token->type == TOK_OP)
        {
            snprintf(item, sizeof item, "%c", kOpChars[token->op]);
        }
        else if (token->type == TOK_LPAREN)
        {
            snprintf(item, sizeof item, "(");
        }
        else if (token->type == TOK_RPAREN)
        {
            snprintf(item, sizeof item, ")");
        }
        else
        {
            snprintf(item, sizeof item, "%.6g", token->number);
        }

        int written = snprintf(buffer + used, size - used, "%s%s", used == 0 ? "" : " ", item);

        if (written < 0 || (size_t)written >= size - used)
        {
            return;
        }

        used += (size_t)written;
    }
}

static CalcStatus listFromArray(TokenList *list, const Token *items, size_t count)
{
    CalcStatus status = tokenListInit(list, count == 0 ? 1 : count);

    if (status != CALC_OK)
    {
        return status;
    }

    for (size_t i = 0; i < count; i++)
    {
        status = tokenListPush(list, &items[i]);

        if (status != CALC_OK)
        {
            tokenListFree(list);
            return status;
        }
    }

    return CALC_OK;
}

/* ---------------------------------------------------------------- token --- */

static void runTokenBlock(void)
{
    blockHeader("token: dynamic token list");
    int passMark = gPassed;
    int failMark = gFailed;

    checkLong("sizeof(Token) == 16", 16, (long)sizeof(Token));
    checkLong("alignof(Token) == 8", 8, (long)alignof(Token));

    checkStatus("tokenListInit(NULL, 4) rejects", CALC_ERR_NULL, tokenListInit(NULL, 4));

    TokenList list;
    memset(&list, 0xAA, sizeof list);
    checkStatus("tokenListInit(&list, 0) rejects", CALC_ERR_NULL, tokenListInit(&list, 0));
    checkBool("failed init leaves data == NULL", true, list.data == NULL);
    checkLong("failed init leaves size == 0", 0, (long)list.size);
    checkLong("failed init leaves capacity == 0", 0, (long)list.capacity);

    checkStatus("tokenListInit(&list, 2) succeeds", CALC_OK, tokenListInit(&list, 2));
    checkLong("initial capacity == 2", 2, (long)list.capacity);
    checkLong("initial size == 0", 0, (long)list.size);

    Token item = TOKEN_NUMBER(1.5);
    checkStatus("tokenListPush(&list, NULL) rejects", CALC_ERR_NULL, tokenListPush(&list, NULL));
    checkStatus("tokenListPush(NULL, &item) rejects", CALC_ERR_NULL, tokenListPush(NULL, &item));

    bool pushed = true;

    for (int i = 0; i < 5; i++)
    {
        item.number = (double)i;

        if (tokenListPush(&list, &item) != CALC_OK)
        {
            pushed = false;
        }
    }

    checkBool("five pushes succeed", true, pushed);
    checkLong("size == 5 after pushes", 5, (long)list.size);
    checkLong("capacity grew to 8", 8, (long)list.capacity);
    checkDouble("data[3] survives the realloc", 3.0, list.data[3].number);
    checkLong("data[4].type survives the realloc", TOK_NUMBER, (long)list.data[4].type);

    checkStatus("tokenListPrint(NULL) rejects", CALC_ERR_NULL, tokenListPrint(NULL));

    checkStatus("tokenListFree(&list) succeeds", CALC_OK, tokenListFree(&list));
    checkBool("free leaves data == NULL", true, list.data == NULL);
    checkLong("free leaves size == 0", 0, (long)list.size);
    checkLong("free leaves capacity == 0", 0, (long)list.capacity);
    checkStatus("second tokenListFree is idempotent", CALC_OK, tokenListFree(&list));
    checkStatus("push after free rejects", CALC_ERR_NULL, tokenListPush(&list, &item));
    checkStatus("tokenListFree(NULL) rejects", CALC_ERR_NULL, tokenListFree(NULL));

    TokenList zeroed = {NULL, 0, 0};
    checkStatus("push into zeroed list rejects", CALC_ERR_NULL, tokenListPush(&zeroed, &item));
    checkStatus("init(&zeroed, 1) succeeds", CALC_OK, tokenListInit(&zeroed, 1));
    checkStatus("free(&zeroed) succeeds", CALC_OK, tokenListFree(&zeroed));

    blockSummary("token", passMark, failMark);
}

/* ---------------------------------------------------------------- lexer --- */

static void checkLexText(const char *label, const char *expr, const char *expected)
{
    TokenList list;

    if (tokenListInit(&list, 4) != CALC_OK)
    {
        checkBool("lexer list init", false, true);
        return;
    }

    CalcStatus status = lexExpression(expr, &list);
    checkStatus(label, CALC_OK, status);

    if (status == CALC_OK)
    {
        char text[TEXT_BUFFER_SIZE];
        char what[TEXT_BUFFER_SIZE];

        listText(&list, text, sizeof text);
        snprintf(what, sizeof what, "%s: token text", label);
        checkText(what, expected, text);
    }

    tokenListFree(&list);
}

static void checkLexNumber(const char *label, const char *expr, double expected)
{
    TokenList list;

    if (tokenListInit(&list, 2) != CALC_OK)
    {
        checkBool("lexer list init", false, true);
        return;
    }

    CalcStatus status = lexExpression(expr, &list);
    checkStatus(label, CALC_OK, status);

    if (status == CALC_OK)
    {
        char what[TEXT_BUFFER_SIZE];

        checkLong("  exactly one token", 1, (long)list.size);
        snprintf(what, sizeof what, "  %s: parsed value", label);
        checkDouble(what, expected, list.data[0].number);
    }

    tokenListFree(&list);
}

static void checkLexError(const char *label, const char *expr, CalcStatus expected)
{
    TokenList list;

    if (tokenListInit(&list, 4) != CALC_OK)
    {
        checkBool("lexer list init", false, true);
        return;
    }

    checkStatus(label, expected, lexExpression(expr, &list));
    tokenListFree(&list);
}

static void runLexerBlock(void)
{
    blockHeader("lexer: expression -> token list");
    int passMark = gPassed;
    int failMark = gFailed;

    TokenList list;
    checkStatus("tokenListInit(&list, 4)", CALC_OK, tokenListInit(&list, 4));

    CalcStatus status = lexExpression("(12 - 4.5) / (1 + 1) * 3", &list);
    checkStatus("lexExpression(reference vector)", CALC_OK, status);
    checkLong("token count == 13", 13, (long)list.size);

    if (status == CALC_OK)
    {
        char text[TEXT_BUFFER_SIZE];

        listText(&list, text, sizeof text);
        checkText("token sequence", "( 12 - 4.5 ) / ( 1 + 1 ) * 3", text);
        checkLong("data[0].type", TOK_LPAREN, (long)list.data[0].type);
        checkDouble("data[1].number", 12.0, list.data[1].number);
        checkLong("data[2].op", OP_SUB, (long)list.data[2].op);
        checkDouble("data[3].number", 4.5, list.data[3].number);
        checkLong("data[3].op is neutral on a number", OP_ADD, (long)list.data[3].op);
        checkLong("data[4].type", TOK_RPAREN, (long)list.data[4].type);
        checkLong("data[5].op", OP_DIV, (long)list.data[5].op);
        checkLong("data[11].op", OP_MUL, (long)list.data[11].op);
        checkDouble("data[12].number", 3.0, list.data[12].number);
    }

    status = lexExpression("(12 - 4.5) / (1 + 1) * 3", &list);
    checkStatus("second call on the same list", CALC_OK, status);
    checkLong("second call resets size to 13", 13, (long)list.size);
    tokenListFree(&list);

    checkLexNumber(".5 is a number", ".5", 0.5);
    checkLexNumber("2. is a number", "2.", 2.0);
    checkLexText("nested parentheses", "((1+2))", "( ( 1 + 2 ) )");
    checkLexText("whitespace is skipped", " 1+2\t+3 ", "1 + 2 + 3");

    checkLexError("empty string", "", CALC_ERR_EMPTY);
    checkLexError("spaces only", "   ", CALC_ERR_EMPTY);
    checkLexError("tabs and newline only", "\t\n", CALC_ERR_EMPTY);
    checkLexError("lone dot", ".", CALC_ERR_SYNTAX);
    checkLexError("double dot", "..5", CALC_ERR_SYNTAX);
    checkLexError("third dot", "1.2.3", CALC_ERR_SYNTAX);
    checkLexError("number after number", "3 4", CALC_ERR_SYNTAX);
    checkLexError("number before paren", "3 (4)", CALC_ERR_SYNTAX);
    checkLexError("empty parens", "()", CALC_ERR_SYNTAX);
    checkLexError("unary minus", "-3", CALC_ERR_SYNTAX);
    checkLexError("trailing operator", "3 +", CALC_ERR_SYNTAX);
    checkLexError("overflow literal", "1e999", CALC_ERR_SYNTAX);
    checkLexError("unknown character", "2 $ 3", CALC_ERR_SYNTAX);
    checkLexError("unclosed paren", "(2 + 3", CALC_ERR_PAREN);
    checkLexError("extra closing paren", "2 + 3)", CALC_ERR_PAREN);
    checkLexError("two unclosed parens", "((1", CALC_ERR_PAREN);

    TokenList probe;
    checkStatus("tokenListInit(&probe, 2)", CALC_OK, tokenListInit(&probe, 2));
    checkStatus("lexExpression(NULL, &probe) rejects", CALC_ERR_NULL, lexExpression(NULL, &probe));
    checkStatus("lexExpression(\"1\", NULL) rejects", CALC_ERR_NULL, lexExpression("1", NULL));

    TokenList zeroed = {NULL, 0, 0};
    checkStatus("lexExpression(\"1\", zeroed list) rejects", CALC_ERR_NULL, lexExpression("1", &zeroed));
    tokenListFree(&probe);

    blockSummary("lexer", passMark, failMark);
}

/* ------------------------------------------------------------------ rpn --- */

static void checkRpnText(const char *label, const char *expr, const char *expectedRpn)
{
    TokenList infix;
    TokenList rpn;

    if (tokenListInit(&infix, 8) != CALC_OK || tokenListInit(&rpn, 8) != CALC_OK)
    {
        checkBool("rpn test list init", false, true);
        return;
    }

    CalcStatus status = lexExpression(expr, &infix);
    char what[TEXT_BUFFER_SIZE];

    snprintf(what, sizeof what, "%s: lexer input", label);
    checkStatus(what, CALC_OK, status);

    if (status == CALC_OK)
    {
        status = infixToRpn(&infix, &rpn);
        checkStatus(label, CALC_OK, status);

        if (status == CALC_OK)
        {
            char text[TEXT_BUFFER_SIZE];

            listText(&rpn, text, sizeof text);
            snprintf(what, sizeof what, "%s: RPN text", label);
            checkText(what, expectedRpn, text);
        }
    }

    tokenListFree(&infix);
    tokenListFree(&rpn);
}

static void checkInfixError(const char *label, const Token *items, size_t count, CalcStatus expected)
{
    TokenList infix;
    TokenList rpn;

    if (listFromArray(&infix, items, count) != CALC_OK)
    {
        checkBool("rpn test list init", false, true);
        return;
    }

    if (tokenListInit(&rpn, 4) != CALC_OK)
    {
        checkBool("rpn test output init", false, true);
        tokenListFree(&infix);
        return;
    }

    checkStatus(label, expected, infixToRpn(&infix, &rpn));

    tokenListFree(&infix);
    tokenListFree(&rpn);
}

static void runRpnBlock(void)
{
    blockHeader("rpn: infix -> postfix (shunting yard)");
    int passMark = gPassed;
    int failMark = gFailed;

    checkRpnText("reference vector", "(12 - 4.5) / (1 + 1) * 3", "12 4.5 - 1 1 + / 3 *");
    checkRpnText("mixed priority", "3 + 4 * 2 / (1 - 5)", "3 4 2 * 1 5 - / +");
    checkRpnText("left associativity", "8 / 2 * 3", "8 2 / 3 *");
    checkRpnText("multiplication first", "2 + 3 * 4", "2 3 4 * +");
    checkRpnText("redundant parens", "((1+2))", "1 2 +");
    checkRpnText("single number", "7", "7");
    checkRpnText("low-prio op after high-prio inside parens", "(1 + 2 * 3 - 4)", "1 2 3 * + 4 -");

    TokenList emptyInfix;
    TokenList rpn;
    checkStatus("tokenListInit(&emptyInfix, 1)", CALC_OK, tokenListInit(&emptyInfix, 1));
    checkStatus("tokenListInit(&rpn, 4)", CALC_OK, tokenListInit(&rpn, 4));

    checkStatus("infixToRpn(NULL, &rpn) rejects", CALC_ERR_NULL, infixToRpn(NULL, &rpn));
    checkStatus("infixToRpn(&emptyInfix, NULL) rejects", CALC_ERR_NULL, infixToRpn(&emptyInfix, NULL));
    checkStatus("infixToRpn on empty list rejects", CALC_ERR_EMPTY, infixToRpn(&emptyInfix, &rpn));

    tokenListFree(&emptyInfix);
    tokenListFree(&rpn);

    const Token strayClose[] = {TOKEN_NUMBER(1.0), TOKEN_RPAREN};
    checkInfixError("stray close paren rejects", strayClose, sizeof strayClose / sizeof *strayClose,
                    CALC_ERR_PAREN);

    const Token strayOpen[] = {TOKEN_LPAREN, TOKEN_NUMBER(1.0)};
    checkInfixError("stray open paren rejects", strayOpen, sizeof strayOpen / sizeof *strayOpen,
                    CALC_ERR_PAREN);

    const Token doubleOp[] = {TOKEN_NUMBER(1.0), TOKEN_OP(OP_ADD), TOKEN_OP(OP_MUL), TOKEN_NUMBER(2.0)};
    checkInfixError("double operator rejects", doubleOp, sizeof doubleOp / sizeof *doubleOp,
                    CALC_ERR_SYNTAX);

    const Token leadingOp[] = {TOKEN_OP(OP_ADD), TOKEN_NUMBER(2.0)};
    checkInfixError("leading operator rejects", leadingOp, sizeof leadingOp / sizeof *leadingOp,
                    CALC_ERR_SYNTAX);

    const Token numBeforeLparen[] = {TOKEN_NUMBER(2.0), TOKEN_LPAREN, TOKEN_NUMBER(3.0), TOKEN_RPAREN};
    checkInfixError("number before lparen rejects", numBeforeLparen,
                    sizeof numBeforeLparen / sizeof *numBeforeLparen, CALC_ERR_SYNTAX);

    const Token emptyParensPlus[] = {TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_OP(OP_ADD), TOKEN_NUMBER(1.0)};
    checkInfixError("empty parens before op rejects", emptyParensPlus,
                    sizeof emptyParensPlus / sizeof *emptyParensPlus, CALC_ERR_SYNTAX);

    const Token sample[] = {TOKEN_NUMBER(1.0), TOKEN_OP(OP_ADD), TOKEN_NUMBER(2.0)};
    TokenList sampleInfix;
    TokenList sampleRpn;
    checkStatus("listFromArray(sample)", CALC_OK, listFromArray(&sampleInfix, sample, 3));
    checkStatus("tokenListInit(&sampleRpn, 4)", CALC_OK, tokenListInit(&sampleRpn, 4));
    checkStatus("first infixToRpn(sample)", CALC_OK, infixToRpn(&sampleInfix, &sampleRpn));
    checkLong("rpn size after first run", 3, (long)sampleRpn.size);
    checkStatus("second infixToRpn(sample)", CALC_OK, infixToRpn(&sampleInfix, &sampleRpn));
    checkLong("rpn size reset on second run", 3, (long)sampleRpn.size);
    tokenListFree(&sampleInfix);
    tokenListFree(&sampleRpn);

    blockSummary("rpn", passMark, failMark);
}

/* ----------------------------------------------------------------- eval --- */

static void checkEvalValue(const char *label, const Token *items, size_t count, double expected)
{
    TokenList list;

    if (listFromArray(&list, items, count) != CALC_OK)
    {
        checkBool("eval test list init", false, true);
        return;
    }

    double result = 0.0;
    CalcStatus status = evalRpn(&list, &result);
    checkStatus(label, CALC_OK, status);

    if (status == CALC_OK)
    {
        char what[TEXT_BUFFER_SIZE];

        snprintf(what, sizeof what, "%s: result", label);
        checkDouble(what, expected, result);
    }

    tokenListFree(&list);
}

static void checkEvalError(const char *label, const Token *items, size_t count, CalcStatus expected)
{
    TokenList list;

    if (listFromArray(&list, items, count) != CALC_OK)
    {
        checkBool("eval test list init", false, true);
        return;
    }

    double result = 0.0;
    checkStatus(label, expected, evalRpn(&list, &result));
    tokenListFree(&list);
}

static void checkEvalExpression(const char *label, const char *expr, double expected)
{
    double result = 0.0;
    CalcStatus status = evalExpression(expr, &result);
    checkStatus(label, CALC_OK, status);

    if (status == CALC_OK)
    {
        char what[TEXT_BUFFER_SIZE];

        snprintf(what, sizeof what, "%s: result", label);
        checkDouble(what, expected, result);
    }
}

static void runEvalBlock(void)
{
    blockHeader("eval: postfix -> double");
    int passMark = gPassed;
    int failMark = gFailed;

    const Token reference[] = {TOKEN_NUMBER(12.0), TOKEN_NUMBER(4.5), TOKEN_OP(OP_SUB), TOKEN_NUMBER(1.0),
                               TOKEN_NUMBER(1.0), TOKEN_OP(OP_ADD), TOKEN_OP(OP_DIV), TOKEN_NUMBER(3.0),
                               TOKEN_OP(OP_MUL)};
    checkEvalValue("reference RPN", reference, sizeof reference / sizeof *reference, 11.25);

    const Token mixed[] = {TOKEN_NUMBER(3.0), TOKEN_NUMBER(4.0), TOKEN_NUMBER(2.0), TOKEN_OP(OP_MUL),
                           TOKEN_NUMBER(1.0), TOKEN_NUMBER(5.0), TOKEN_OP(OP_SUB), TOKEN_OP(OP_DIV),
                           TOKEN_OP(OP_ADD)};
    checkEvalValue("mixed priority RPN", mixed, sizeof mixed / sizeof *mixed, 1.0);

    const Token subtraction[] = {TOKEN_NUMBER(2.0), TOKEN_NUMBER(3.0), TOKEN_OP(OP_SUB)};
    checkEvalValue("lhs - rhs order", subtraction, sizeof subtraction / sizeof *subtraction, -1.0);

    const Token division[] = {TOKEN_NUMBER(7.0), TOKEN_NUMBER(2.0), TOKEN_OP(OP_DIV)};
    checkEvalValue("division keeps fraction", division, sizeof division / sizeof *division, 3.5);

    const Token single[] = {TOKEN_NUMBER(7.0)};
    checkEvalValue("single number", single, sizeof single / sizeof *single, 7.0);

    const Token divZero[] = {TOKEN_NUMBER(5.0), TOKEN_NUMBER(0.0), TOKEN_OP(OP_DIV)};
    checkEvalError("division by zero", divZero, sizeof divZero / sizeof *divZero, CALC_ERR_DIV_ZERO);

    const Token tooFew[] = {TOKEN_NUMBER(3.0), TOKEN_OP(OP_ADD)};
    checkEvalError("too few operands", tooFew, sizeof tooFew / sizeof *tooFew, CALC_ERR_SYNTAX);

    const Token leftovers[] = {TOKEN_NUMBER(1.0), TOKEN_NUMBER(2.0)};
    checkEvalError("leftovers in stack", leftovers, sizeof leftovers / sizeof *leftovers, CALC_ERR_SYNTAX);

    TokenList empty;
    checkStatus("tokenListInit(&empty, 1)", CALC_OK, tokenListInit(&empty, 1));
    double result = 0.0;
    checkStatus("evalRpn on empty list rejects", CALC_ERR_EMPTY, evalRpn(&empty, &result));
    tokenListFree(&empty);

    checkStatus("evalRpn(NULL, &result) rejects", CALC_ERR_NULL, evalRpn(NULL, &result));
    checkStatus("evalRpn(&empty, NULL) rejects", CALC_ERR_NULL, evalRpn(&empty, NULL));

    checkEvalExpression("evalExpression(reference)", "(12 - 4.5) / (1 + 1) * 3", 11.25);
    checkEvalExpression("evalExpression(spec example)", "(12 - 4) / (1 + 1) * 3", 12.0);
    checkEvalExpression("evalExpression(priority)", "3 + 4 * 2 / (1 - 5)", 1.0);
    checkEvalExpression("evalExpression(subtraction)", "2 - 3", -1.0);
    checkEvalExpression("evalExpression(decimal)", ".5 + .5", 1.0);

    double value = 0.0;
    checkStatus("evalExpression(\"1/0\")", CALC_ERR_DIV_ZERO, evalExpression("1/0", &value));
    checkStatus("evalExpression(\"3 +\")", CALC_ERR_SYNTAX, evalExpression("3 +", &value));
    checkStatus("evalExpression(\"\")", CALC_ERR_EMPTY, evalExpression("", &value));
    checkStatus("evalExpression(\"(1+2\")", CALC_ERR_PAREN, evalExpression("(1+2", &value));
    checkStatus("evalExpression(NULL, &value)", CALC_ERR_NULL, evalExpression(NULL, &value));
    checkStatus("evalExpression(\"1\", NULL)", CALC_ERR_NULL, evalExpression("1", NULL));

    blockSummary("eval", passMark, failMark);
}

/* ----------------------------------------------------------------- main --- */

static void printUsage(const char *program)
{
    fprintf(stderr, "usage: %s [token|lexer|rpn|eval]\n", program);
    fprintf(stderr, "       no argument runs every enabled block in order\n");
    fprintf(stderr, "       token %s, lexer %s, rpn %s, eval %s\n",
            ENABLE_TOKEN_BLOCK ? "enabled" : "disabled",
            ENABLE_LEXER_BLOCK ? "enabled" : "disabled",
            ENABLE_RPN_BLOCK ? "enabled" : "disabled",
            ENABLE_EVAL_BLOCK ? "enabled" : "disabled");
}

int main(int argc, char **argv)
{
    if (argc > 2)
    {
        printUsage(argv[0]);
        return EXIT_FAILURE;
    }

    const char *only = argc == 2 ? argv[1] : NULL;
    bool selected = false;
    int ranCount = 0;

    if (only == NULL || strcmp(only, "token") == 0)
    {
        selected = true;

        if (ENABLE_TOKEN_BLOCK)
        {
            runTokenBlock();
            ranCount++;
        }
        else
        {
            skipBlock("token");
        }
    }

    if (only == NULL || strcmp(only, "lexer") == 0)
    {
        selected = true;

        if (ENABLE_LEXER_BLOCK)
        {
            runLexerBlock();
            ranCount++;
        }
        else
        {
            skipBlock("lexer");
        }
    }

    if (only == NULL || strcmp(only, "rpn") == 0)
    {
        selected = true;

        if (ENABLE_RPN_BLOCK)
        {
            runRpnBlock();
            ranCount++;
        }
        else
        {
            skipBlock("rpn");
        }
    }

    if (only == NULL || strcmp(only, "eval") == 0)
    {
        selected = true;

        if (ENABLE_EVAL_BLOCK)
        {
            runEvalBlock();
            ranCount++;
        }
        else
        {
            skipBlock("eval");
        }
    }

    if (!selected)
    {
        fprintf(stderr, "unknown block: %s\n", only);
        printUsage(argv[0]);
        return EXIT_FAILURE;
    }

    if (gSkippedCount > 0)
    {
        printf(ANSI_YELLOW "skipped:");

        for (int i = 0; i < gSkippedCount; i++)
        {
            printf(" %s", gSkipped[i]);
        }

        printf(" (module not implemented yet, see ENABLE_*_BLOCK)" ANSI_RESET "\n");
    }

    if (ranCount == 0)
    {
        printf(ANSI_YELLOW "SUMMARY: nothing to run, every requested block is disabled" ANSI_RESET "\n");
        return EXIT_SUCCESS;
    }

    if (gFailed != 0)
    {
        printf("\n" ANSI_RED "SUMMARY: %d checks passed, %d failed" ANSI_RESET "\n", gPassed, gFailed);
        return EXIT_FAILURE;
    }

    printf("\n" ANSI_GREEN "SUMMARY: %d checks passed, 0 failed" ANSI_RESET "\n", gPassed);
    return EXIT_SUCCESS;
}
