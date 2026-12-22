#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bst.h"

/* Colored layers: tree (init/insert/contains) -> prefix (suggest) -> remove (remove/destroy).
   Run one layer by name, or every enabled layer without arguments.

   With ENABLE_COMPACT_OUTPUT == 1 a green layer prints one [PASS ALL] line and a failed
   layer prints PASSED/FAILED plus failed checks only. Set it to 0 for the old full
   output; -v / --verbose forces full output even in compact mode.

   Flip a switch to 1 only when its layer stops being a stub: a disabled layer is
   skipped in the full run and reports a note when requested alone. */

#define ENABLE_TREE_BLOCK 1
#define ENABLE_PREFIX_BLOCK 1
#define ENABLE_REMOVE_BLOCK 1
#define ENABLE_COMPACT_OUTPUT 1

#define MAX_BLOCK_COUNT 3
#define MAX_STORED_FAILURES 512
#define FAILURE_WHAT_SIZE 192
#define FAILURE_VALUE_SIZE 512

#define ANSI_RESET "\x1b[0m"
#define ANSI_GREEN "\x1b[32m"
#define ANSI_RED "\x1b[31m"
#define ANSI_YELLOW "\x1b[33m"
#define ANSI_CYAN "\x1b[36m"

typedef struct
{
    char what[FAILURE_WHAT_SIZE];
    char expected[FAILURE_VALUE_SIZE];
    char actual[FAILURE_VALUE_SIZE];
} FailureRecord;

static int gPassed = 0;
static int gFailed = 0;
static bool gVerbose = (ENABLE_COMPACT_OUTPUT == 0);
static FailureRecord gFailures[MAX_STORED_FAILURES];
static int gFailureCount = 0;
static const char *gSkipped[MAX_BLOCK_COUNT];
static int gSkippedCount = 0;

static void printFailure(const char *what, const char *expected, const char *actual)
{
    printf(ANSI_RED "[FAIL]" ANSI_RESET " %s\n", what);
    printf(ANSI_YELLOW "       expected: %s\n       actual:   %s\n" ANSI_RESET, expected, actual);
}

static void passLine(const char *what)
{
    gPassed++;

    if (gVerbose)
    {
        printf(ANSI_GREEN "[PASS]" ANSI_RESET " %s\n", what);
    }
}

static void failLine(const char *what, const char *expected, const char *actual)
{
    gFailed++;

    if (gVerbose)
    {
        printFailure(what, expected, actual);
        return;
    }

    if (gFailureCount < MAX_STORED_FAILURES)
    {
        FailureRecord *slot = &gFailures[gFailureCount++];

        snprintf(slot->what, sizeof slot->what, "%s", what);
        snprintf(slot->expected, sizeof slot->expected, "%s", expected);
        snprintf(slot->actual, sizeof slot->actual, "%s", actual);
    }
}

static void blockHeader(const char *title)
{
    gFailureCount = 0;

    if (gVerbose)
    {
        printf("\n" ANSI_CYAN "=== %s ===" ANSI_RESET "\n", title);
    }
}

static void blockSummary(const char *title, int passMark, int failMark)
{
    int passed = gPassed - passMark;
    int failed = gFailed - failMark;

    if (gVerbose)
    {
        if (failed == 0)
        {
            printf(ANSI_GREEN "--- %s: %d/%d checks passed" ANSI_RESET "\n", title, passed, passed);
            return;
        }

        printf(ANSI_RED "--- %s: %d passed, %d failed" ANSI_RESET "\n", title, passed, failed);
        return;
    }

    if (failed == 0)
    {
        printf(ANSI_GREEN "[PASS ALL] %s (%d/%d)" ANSI_RESET "\n", title, passed, passed);
        return;
    }

    printf(ANSI_RED "[FAIL] %s: PASSED: %d, FAILED: %d" ANSI_RESET "\n", title, passed, failed);

    for (int i = 0; i < gFailureCount; i++)
    {
        printFailure(gFailures[i].what, gFailures[i].expected, gFailures[i].actual);
    }

    gFailureCount = 0;
}

static void skipBlock(const char *name)
{
    if (gSkippedCount < MAX_BLOCK_COUNT)
    {
        gSkipped[gSkippedCount++] = name;
    }
}

static void checkInt(const char *what, long expected, long actual)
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

static void checkSize(const char *what, size_t expected, size_t actual)
{
    if (expected == actual)
    {
        passLine(what);
        return;
    }

    char expectedText[32];
    char actualText[32];

    snprintf(expectedText, sizeof expectedText, "%zu", expected);
    snprintf(actualText, sizeof actualText, "%zu", actual);
    failLine(what, expectedText, actualText);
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

static void checkText(const char *what, const char *expected, const char *actual)
{
    if (actual == NULL)
    {
        failLine(what, expected, "(null)");
        return;
    }

    if (strcmp(expected, actual) == 0)
    {
        passLine(what);
        return;
    }

    failLine(what, expected, actual);
}

/* Recursive check of the BST ordering invariant: low < key < high on every subtree. */
static bool subtreeInvariant(const BstNode *node, const char *lowExclusive, const char *highExclusive,
                             size_t *outNodes)
{
    if (node == NULL)
    {
        return true;
    }

    if (node->key == NULL)
    {
        return false;
    }

    if (lowExclusive != NULL && strcmp(node->key, lowExclusive) <= 0)
    {
        return false;
    }

    if (highExclusive != NULL && strcmp(node->key, highExclusive) >= 0)
    {
        return false;
    }

    (*outNodes)++;

    return subtreeInvariant(node->left, lowExclusive, node->key, outNodes)
           && subtreeInvariant(node->right, node->key, highExclusive, outNodes);
}

/* Two invariants on one pass: ordering holds and every node is counted in tree->count. */
static void checkInvariants(const BstTree *tree, const char *what)
{
    char label[192];
    size_t nodes = 0;
    bool ordered = subtreeInvariant(tree->root, NULL, NULL, &nodes);

    snprintf(label, sizeof label, "%s: BST ordering holds", what);
    checkBool(label, true, ordered);
    snprintf(label, sizeof label, "%s: node walk matches count", what);
    checkSize(label, tree->count, nodes);
}

/* Calls bstSuggestPrefix and compares returned count and lexicographic output. */
static void checkPrefix(const BstTree *tree, const char *what, const char *prefix, size_t maxOut,
                        const char *const *expected, size_t expectedCount)
{
    const char *out[16];
    char label[192];
    size_t got;

    for (size_t i = 0; i < 16; i++)
    {
        out[i] = NULL;
    }

    got = bstSuggestPrefix(tree, prefix, out, maxOut);

    snprintf(label, sizeof label, "%s: returned count", what);
    checkSize(label, expectedCount, got);

    for (size_t i = 0; i < expectedCount; i++)
    {
        snprintf(label, sizeof label, "%s: outKeys[%zu]", what, i);
        checkText(label, expected[i], out[i]);
    }
}

/* ---------------------------------------------------------------- layer 1 --- */

static void runTreeBlock(void)
{
    blockHeader("layer 1: bstInit, bstInsert, bstContains");
    int passMark = gPassed;
    int failMark = gFailed;
    BstTree tree;

    memset(&tree, 0xAA, sizeof tree);
    bstInit(&tree);
    checkBool("bstInit sets root to NULL", true, tree.root == NULL);
    checkSize("bstInit sets count to 0", 0, tree.count);

    bstInit(NULL);
    passLine("bstInit(NULL) does not crash");

    checkInt("bstInsert(NULL, \"a\") rejects", -1, bstInsert(NULL, "a"));
    checkInt("bstInsert(&tree, NULL) rejects", -1, bstInsert(&tree, NULL));
    checkInt("bstInsert(&tree, \"\") rejects", -1, bstInsert(&tree, ""));
    checkSize("rejected inserts keep count at 0", 0, tree.count);
    checkBool("empty tree contains nothing", false, bstContains(&tree, "apple"));
    checkBool("bstContains(NULL, \"apple\") is false", false, bstContains(NULL, "apple"));
    checkBool("bstContains(&tree, NULL) is false", false, bstContains(&tree, NULL));
    checkBool("bstContains(&tree, \"\") is false", false, bstContains(&tree, ""));

    checkInt("insert apple", 0, bstInsert(&tree, "apple"));
    checkSize("count is 1 after first insert", 1, tree.count);
    checkBool("contains finds apple", true, bstContains(&tree, "apple"));
    checkBool("contains misses banana", false, bstContains(&tree, "banana"));

    checkInt("insert cherry", 0, bstInsert(&tree, "cherry"));
    checkInt("insert banana", 0, bstInsert(&tree, "banana"));
    checkInt("insert date", 0, bstInsert(&tree, "date"));
    checkSize("count is 4 after four keys", 4, tree.count);
    checkBool("contains finds cherry", true, bstContains(&tree, "cherry"));
    checkBool("contains finds banana", true, bstContains(&tree, "banana"));
    checkBool("contains finds date", true, bstContains(&tree, "date"));
    checkBool("contains misses elderberry", false, bstContains(&tree, "elderberry"));
    checkInvariants(&tree, "after 4 inserts");

    checkInt("duplicate apple returns 1", 1, bstInsert(&tree, "apple"));
    checkSize("duplicate insert keeps count at 4", 4, tree.count);
    checkInvariants(&tree, "after duplicate");

    char buffer[] = "elderberry";

    checkInt("insert elderberry from mutable buffer", 0, bstInsert(&tree, buffer));
    buffer[0] = 'X';
    checkBool("stored key is a heap copy", true, bstContains(&tree, "elderberry"));
    checkBool("mutated buffer key is not stored", false, bstContains(&tree, "Xlderberry"));
    checkSize("count is 5 after copy insert", 5, tree.count);
    checkInvariants(&tree, "after copy insert");

    bstDestroy(&tree);
    blockSummary("tree", passMark, failMark);
}

/* ---------------------------------------------------------------- layer 2 --- */

static void runPrefixBlock(void)
{
    blockHeader("layer 2: bstSuggestPrefix");
    int passMark = gPassed;
    int failMark = gFailed;
    BstTree tree = {0};
    const char *words[] = {"banana", "apple", "apricot", "app", "bat", "ape", "banana", "apple"};
    static const char *const expAp[] = {"ape", "app", "apple", "apricot"};
    static const char *const expApTwo[] = {"ape", "app"};
    static const char *const expEmptyThree[] = {"ape", "app", "apple"};
    static const char *const expEmptyAll[] = {"ape", "app", "apple", "apricot", "banana", "bat"};
    static const char *const expApp[] = {"app", "apple"};
    static const char *const expBanana[] = {"banana"};

    bstInit(&tree);

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++)
    {
        bstInsert(&tree, words[i]);
    }

    checkSize("seed tree has 6 unique words", 6, tree.count);
    checkInvariants(&tree, "seed tree");

    checkPrefix(&tree, "prefix 'ap'", "ap", 8, expAp, 4);
    checkPrefix(&tree, "prefix 'ap' maxOut 2", "ap", 2, expApTwo, 2);
    checkPrefix(&tree, "prefix 'app'", "app", 8, expApp, 2);
    checkPrefix(&tree, "prefix 'ban'", "ban", 8, expBanana, 1);
    checkPrefix(&tree, "prefix 'z' no matches", "z", 8, NULL, 0);
    checkPrefix(&tree, "empty prefix maxOut 3", "", 3, expEmptyThree, 3);
    checkPrefix(&tree, "empty prefix maxOut 16", "", 16, expEmptyAll, 6);

    const char *out[4] = {NULL, NULL, NULL, NULL};

    checkSize("maxOut 0 returns 0", 0, bstSuggestPrefix(&tree, "a", out, 0));
    checkBool("maxOut 0 leaves outKeys untouched", true, out[0] == NULL);
    checkSize("NULL tree returns 0", 0, bstSuggestPrefix(NULL, "a", out, 4));
    checkSize("NULL prefix returns 0", 0, bstSuggestPrefix(&tree, NULL, out, 4));
    checkSize("NULL outKeys with maxOut > 0 returns 0", 0, bstSuggestPrefix(&tree, "a", NULL, 4));
    checkSize("NULL outKeys with maxOut 0 returns 0", 0, bstSuggestPrefix(&tree, "a", NULL, 0));

    bstDestroy(&tree);
    blockSummary("prefix", passMark, failMark);
}

/* ---------------------------------------------------------------- layer 3 --- */

static void runRemoveBlock(void)
{
    blockHeader("layer 3: bstRemove, bstDestroy");
    int passMark = gPassed;
    int failMark = gFailed;
    BstTree tree = {0};
    const char *words[] = {"m", "c", "x", "a", "e", "n", "z", "b", "d", "f"};
    const char *afterTwoChildren[] = {"b", "d", "e", "f", "m", "n", "x"};
    const char *afterRoot[] = {"b", "d", "e", "f", "n", "x"};

    bstInit(&tree);

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++)
    {
        bstInsert(&tree, words[i]);
    }

    checkSize("seed tree has 10 words", 10, tree.count);
    checkInvariants(&tree, "seed tree");

    checkInt("bstRemove(NULL, \"m\") rejects", -1, bstRemove(NULL, "m"));
    checkInt("bstRemove(&tree, NULL) rejects", -1, bstRemove(&tree, NULL));
    checkInt("bstRemove(&tree, \"\") rejects", -1, bstRemove(&tree, ""));
    checkSize("rejected removes keep count at 10", 10, tree.count);

    checkInt("remove missing key returns 1", 1, bstRemove(&tree, "q"));
    checkSize("missing remove keeps count at 10", 10, tree.count);
    checkInvariants(&tree, "after missing remove");

    checkInt("remove leaf z", 0, bstRemove(&tree, "z"));
    checkSize("count is 9 after leaf remove", 9, tree.count);
    checkBool("z is gone", false, bstContains(&tree, "z"));
    checkBool("x still present", true, bstContains(&tree, "x"));
    checkInvariants(&tree, "after leaf remove");

    checkInt("remove one-child a", 0, bstRemove(&tree, "a"));
    checkSize("count is 8 after one-child remove", 8, tree.count);
    checkBool("a is gone", false, bstContains(&tree, "a"));
    checkBool("orphaned child b is reattached", true, bstContains(&tree, "b"));
    checkInvariants(&tree, "after one-child remove");

    checkInt("remove two-children c", 0, bstRemove(&tree, "c"));
    checkSize("count is 7 after two-children remove", 7, tree.count);
    checkBool("c is gone", false, bstContains(&tree, "c"));

    for (size_t i = 0; i < sizeof afterTwoChildren / sizeof afterTwoChildren[0]; i++)
    {
        char label[96];

        snprintf(label, sizeof label, "keeps %s after two-children remove", afterTwoChildren[i]);
        checkBool(label, true, bstContains(&tree, afterTwoChildren[i]));
    }

    checkInvariants(&tree, "after two-children remove");

    checkInt("remove root m with two children", 0, bstRemove(&tree, "m"));
    checkSize("count is 6 after root remove", 6, tree.count);
    checkBool("m is gone", false, bstContains(&tree, "m"));

    for (size_t i = 0; i < sizeof afterRoot / sizeof afterRoot[0]; i++)
    {
        char label[96];

        snprintf(label, sizeof label, "keeps %s after root remove", afterRoot[i]);
        checkBool(label, true, bstContains(&tree, afterRoot[i]));
    }

    checkInvariants(&tree, "after root remove");

    for (size_t i = 0; i < sizeof afterRoot / sizeof afterRoot[0]; i++)
    {
        char label[96];

        snprintf(label, sizeof label, "remove remaining %s", afterRoot[i]);
        checkInt(label, 0, bstRemove(&tree, afterRoot[i]));
        snprintf(label, sizeof label, "%s is gone", afterRoot[i]);
        checkBool(label, false, bstContains(&tree, afterRoot[i]));
        checkInvariants(&tree, "during drain");
    }

    checkSize("count is 0 after draining", 0, tree.count);
    checkBool("root is NULL after draining", true, tree.root == NULL);
    checkInt("remove from empty tree returns 1", 1, bstRemove(&tree, "a"));
    checkSize("empty remove keeps count at 0", 0, tree.count);

    BstTree second = {0};

    bstInit(&second);
    bstInsert(&second, "one");
    bstInsert(&second, "two");
    bstInsert(&second, "three");
    checkSize("second tree has 3 words", 3, second.count);

    bstDestroy(&second);
    checkBool("bstDestroy nulls root", true, second.root == NULL);
    checkSize("bstDestroy zeroes count", 0, second.count);
    checkBool("destroyed tree contains nothing", false, bstContains(&second, "two"));

    bstDestroy(&second);
    checkBool("second bstDestroy is idempotent (root)", true, second.root == NULL);
    checkSize("second bstDestroy is idempotent (count)", 0, second.count);

    bstDestroy(NULL);
    passLine("bstDestroy(NULL) does not crash");

    bstInit(&second);
    checkInt("insert after destroy succeeds", 0, bstInsert(&second, "fresh"));
    checkSize("count is 1 after re-insert", 1, second.count);
    bstDestroy(&second);

    blockSummary("remove", passMark, failMark);
}

static void printUsage(const char *program)
{
    printf("usage: %s [tree|prefix|remove] [-v|--verbose]\n", program);
}

int main(int argc, char **argv)
{
    const char *only = NULL;
    bool selected = false;
    int ranCount = 0;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0)
        {
            gVerbose = true;
        }
        else if (only == NULL)
        {
            only = argv[i];
        }
        else
        {
            fprintf(stderr, "unexpected argument: %s\n", argv[i]);
            printUsage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (only == NULL || strcmp(only, "tree") == 0)
    {
        selected = true;

        if (ENABLE_TREE_BLOCK)
        {
            runTreeBlock();
            ranCount++;
        }
        else
        {
            skipBlock("tree");
        }
    }

    if (only == NULL || strcmp(only, "prefix") == 0)
    {
        selected = true;

        if (ENABLE_PREFIX_BLOCK)
        {
            runPrefixBlock();
            ranCount++;
        }
        else
        {
            skipBlock("prefix");
        }
    }

    if (only == NULL || strcmp(only, "remove") == 0)
    {
        selected = true;

        if (ENABLE_REMOVE_BLOCK)
        {
            runRemoveBlock();
            ranCount++;
        }
        else
        {
            skipBlock("remove");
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

        printf(" (layer not implemented yet, see ENABLE_*_BLOCK)" ANSI_RESET "\n");
    }

    if (ranCount == 0)
    {
        printf(ANSI_YELLOW "SUMMARY: nothing to run, every requested layer is disabled" ANSI_RESET "\n");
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
