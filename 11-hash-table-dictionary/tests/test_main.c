#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "hash_table.h"
#include "word_analyzer.h"

/* Colored layers from spec section 5: table -> collisions/removal -> rehashing -> analyzer.
   Run one layer by name, or every enabled layer without arguments.

   With ENABLE_COMPACT_OUTPUT == 1 a green layer prints one [PASS ALL] line and a failed
   layer prints PASSED/FAILED plus failed checks only. Set it to 0 for the old full
   output; -v / --verbose forces full output even in compact mode.

   Flip a switch to 1 only when its layer stops being a stub: a disabled layer is
   skipped in the full run and reports a note when requested alone. */

#define ENABLE_TABLE_BLOCK 1
#define ENABLE_COLLISIONS_BLOCK 1
#define ENABLE_REHASH_BLOCK 1
#define ENABLE_ANALYZER_BLOCK 1
#define ENABLE_COMPACT_OUTPUT 1

#define MAX_BLOCK_COUNT 4
#define STRESS_UNIQUE_WORDS 1000
#define KEY_SIZE 32
#define MAX_STORED_FAILURES 512
#define FAILURE_WHAT_SIZE 192
#define FAILURE_VALUE_SIZE 512
#define WA_FILE_FIXTURE_PATH "tests/.wa_index_file_fixture.tmp"
#define WA_FILE_LONG_CHARS (5 * WA_MAX_WORD_LEN)

/* Pre-filled *outCount: a failed htGet must leave this value behind (spec 4.1). */
#define OUT_COUNT_SENTINEL ((size_t)424242)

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

static void checkU64(const char *what, uint64_t expected, uint64_t actual)
{
    if (expected == actual)
    {
        passLine(what);
        return;
    }

    char expectedText[32];
    char actualText[32];

    snprintf(expectedText, sizeof expectedText, "%llu", (unsigned long long)expected);
    snprintf(actualText, sizeof actualText, "%llu", (unsigned long long)actual);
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
    if (strcmp(expected, actual) == 0)
    {
        passLine(what);
        return;
    }

    failLine(what, expected, actual);
}

/* Walks one bucket without touching table internals beyond the public layout. */
static size_t chainLength(const HashTable *ht, size_t index)
{
    size_t length = 0;

    for (const HashEntry *entry = ht->buckets[index]; entry != NULL; entry = entry->next)
    {
        length++;
    }

    return length;
}

/* Three invariants from spec 3.3 on one pass: bucket index, node payload, chain sum. */
static void checkTableInvariants(const HashTable *ht, const char *what)
{
    char label[128];
    size_t total = 0;
    size_t misplaced = 0;
    size_t broken = 0;

    for (size_t i = 0; i < ht->capacity; i++)
    {
        for (const HashEntry *entry = ht->buckets[i]; entry != NULL; entry = entry->next)
        {
            total++;

            if (entry->hash % ht->capacity != i)
            {
                misplaced++;
            }

            if (entry->key == NULL || entry->count == 0 || entry->hash != htHashDjb2(entry->key))
            {
                broken++;
            }
        }
    }

    snprintf(label, sizeof label, "%s: every node sits in hash %% capacity bucket", what);
    checkSize(label, 0, misplaced);
    snprintf(label, sizeof label, "%s: every node keeps key, count and cached hash", what);
    checkSize(label, 0, broken);
    snprintf(label, sizeof label, "%s: chain lengths sum to table->count", what);
    checkSize(label, ht->count, total);
}

/* ---------------------------------------------------------------- layer 1 --- */

static void runTableBlock(void)
{
    blockHeader("layer 1: init, hash, increments, lookup");
    int passMark = gPassed;
    int failMark = gFailed;

    checkU64("htHashDjb2(NULL) == 0", 0, htHashDjb2(NULL));
    checkU64("htHashDjb2(\"\") == 5381", 5381, htHashDjb2(""));
    checkU64("htHashDjb2(\"a\") == 177670", 177670, htHashDjb2("a"));
    checkU64("htHashDjb2 is deterministic", htHashDjb2("hello"), htHashDjb2("hello"));
    checkBool("different keys give different hashes", true, htHashDjb2("apple") != htHashDjb2("banana"));

    checkInt("htInit(NULL, 0) rejects", -1, htInit(NULL, 0));

    HashTable ht;
    memset(&ht, 0xAA, sizeof ht);
    int initStatus = htInit(&ht, 0);

    checkInt("htInit(&ht, 0) succeeds", 0, initStatus);

    if (initStatus != 0)
    {
        blockSummary("layer 1", passMark, failMark);
        return;
    }

    checkSize("initialCapacity == 0 falls back to HT_INITIAL_CAPACITY", HT_INITIAL_CAPACITY, ht.capacity);
    checkBool("buckets are allocated", true, ht.buckets != NULL);
    checkSize("count starts at 0", 0, ht.count);
    checkSize("collisions start at 0", 0, ht.collisions);
    checkDouble("load factor of an empty table", 0.0, htLoadFactor(&ht));

    checkInt("htIncrement(NULL, \"apple\") rejects", -1, htIncrement(NULL, "apple"));
    checkInt("htIncrement(&ht, NULL) rejects", -1, htIncrement(&ht, NULL));
    checkInt("htIncrement(&ht, \"\") rejects", -1, htIncrement(&ht, ""));
    checkSize("rejected increments leave count 0", 0, ht.count);

    checkInt("htIncrement(&ht, \"apple\") succeeds", 0, htIncrement(&ht, "apple"));
    checkSize("first unique key", 1, ht.count);
    checkInt("htContains(\"apple\") == 1", 1, htContains(&ht, "apple"));
    checkInt("htContains(\"banana\") == 0", 0, htContains(&ht, "banana"));

    size_t count = 0;
    checkInt("htGet(&ht, \"apple\", &count) succeeds", 0, htGet(&ht, "apple", &count));
    checkSize("apple count == 1", 1, count);

    count = OUT_COUNT_SENTINEL;
    checkInt("htGet on a missing key returns -1", -1, htGet(&ht, "banana", &count));
    checkSize("failed htGet leaves *outCount untouched", OUT_COUNT_SENTINEL, count);

    count = OUT_COUNT_SENTINEL;
    checkInt("htGet on an empty key returns -1", -1, htGet(&ht, "", &count));
    checkSize("empty-key htGet leaves *outCount untouched", OUT_COUNT_SENTINEL, count);

    checkInt("htIncrement(&ht, \"apple\") again", 0, htIncrement(&ht, "apple"));
    checkSize("duplicate does not grow the unique count", 1, ht.count);
    checkSize("duplicate does not add a node", 1, chainLength(&ht, (size_t)(htHashDjb2("apple") % ht.capacity)));
    checkInt("htGet(&ht, \"apple\", &count) after duplicate", 0, htGet(&ht, "apple", &count));
    checkSize("apple count == 2", 2, count);

    checkInt("htIncrement(&ht, \"banana\") succeeds", 0, htIncrement(&ht, "banana"));
    checkInt("htIncrement(&ht, \"cherry\") succeeds", 0, htIncrement(&ht, "cherry"));
    checkSize("three unique keys", 3, ht.count);
    checkDouble("load factor == 3 / 16", 3.0 / 16.0, htLoadFactor(&ht));
    checkTableInvariants(&ht, "after three inserts");

    checkInt("htRemove(&ht, \"banana\") succeeds", 0, htRemove(&ht, "banana"));
    checkSize("unique count drops to 2", 2, ht.count);
    checkInt("htContains(\"banana\") == 0 after removal", 0, htContains(&ht, "banana"));
    count = OUT_COUNT_SENTINEL;
    checkInt("htGet on a removed key returns -1", -1, htGet(&ht, "banana", &count));
    checkSize("removed-key htGet leaves *outCount untouched", OUT_COUNT_SENTINEL, count);
    checkTableInvariants(&ht, "after removal");

    htFree(&ht);
    checkBool("htFree leaves buckets == NULL", true, ht.buckets == NULL);
    checkSize("htFree leaves capacity == 0", 0, ht.capacity);
    checkSize("htFree leaves count == 0", 0, ht.count);
    checkSize("htFree leaves collisions == 0", 0, ht.collisions);

    initStatus = htInit(&ht, 8);
    checkInt("htInit(&ht, 8) succeeds", 0, initStatus);

    if (initStatus == 0)
    {
        checkSize("explicit initial capacity is honored", 8, ht.capacity);
        htFree(&ht);
    }

    blockSummary("layer 1", passMark, failMark);
}

/* ---------------------------------------------------------------- layer 2 --- */

static void runCollisionsBlock(void)
{
    blockHeader("layer 2: forced collisions, removal from head/middle/tail");
    int passMark = gPassed;
    int failMark = gFailed;

    HashTable ht;
    memset(&ht, 0, sizeof ht);
    int initStatus = htInit(&ht, 16);

    checkInt("htInit(&ht, 16) succeeds", 0, initStatus);

    if (initStatus != 0)
    {
        blockSummary("layer 2", passMark, failMark);
        return;
    }

    /* Collect three distinct keys that land in one bucket, so a real 3-node chain appears. */
    size_t targetIndex = (size_t)(htHashDjb2("seed") % ht.capacity);
    char chainKeys[3][KEY_SIZE];
    size_t found = 0;

    for (size_t i = 0; i < 5000 && found < 3; i++)
    {
        char candidate[KEY_SIZE];

        snprintf(candidate, sizeof candidate, "key%zu", i);

        if ((size_t)(htHashDjb2(candidate) % ht.capacity) == targetIndex)
        {
            snprintf(chainKeys[found], sizeof chainKeys[found], "%s", candidate);
            found++;
        }
    }

    checkSize("three keys share one bucket", 3, found);

    if (found < 3)
    {
        htFree(&ht);
        blockSummary("layer 2", passMark, failMark);
        return;
    }

    for (size_t i = 0; i < 3; i++)
    {
        checkInt("colliding insert succeeds", 0, htIncrement(&ht, chainKeys[i]));
    }

    checkSize("unique count counts colliding keys", 3, ht.count);
    checkSize("one bucket holds all three nodes", 3, chainLength(&ht, targetIndex));
    checkSize("collisions counts inserts into a non-empty bucket", 2, ht.collisions);
    checkTableInvariants(&ht, "after colliding inserts");

    checkInt("htIncrement on an existing chain node", 0, htIncrement(&ht, chainKeys[1]));
    checkSize("repeat on a chain node keeps count 3", 3, ht.count);
    checkSize("repeat on a chain node adds no collisions", 2, ht.collisions);
    checkSize("repeat on a chain node adds no node", 3, chainLength(&ht, targetIndex));

    /* Insert order is head-first: chain is chainKeys[2] -> chainKeys[1] -> chainKeys[0]. */
    checkInt("htRemove of the middle node succeeds", 0, htRemove(&ht, chainKeys[1]));
    checkSize("middle removal drops the unique count", 2, ht.count);
    checkInt("middle removal keeps the head", 1, htContains(&ht, chainKeys[2]));
    checkInt("middle removal keeps the tail", 1, htContains(&ht, chainKeys[0]));
    checkInt("middle removal drops the key itself", 0, htContains(&ht, chainKeys[1]));
    checkSize("middle removal leaves a 2-node chain", 2, chainLength(&ht, targetIndex));

    checkInt("htRemove of the tail node succeeds", 0, htRemove(&ht, chainKeys[0]));
    checkSize("tail removal drops the unique count", 1, ht.count);
    checkSize("tail removal leaves a 1-node chain", 1, chainLength(&ht, targetIndex));

    checkInt("htRemove of the head node succeeds", 0, htRemove(&ht, chainKeys[2]));
    checkSize("head removal empties the table", 0, ht.count);
    checkBool("head removal empties the bucket", true, ht.buckets[targetIndex] == NULL);
    checkDouble("load factor of an emptied table", 0.0, htLoadFactor(&ht));

    checkInt("htRemove of a missing key rejects", -1, htRemove(&ht, "no-such-word"));
    checkSize("failed removal leaves count 0", 0, ht.count);
    checkInt("htRemove(NULL, \"x\") rejects", -1, htRemove(NULL, "x"));

    htFree(&ht);
    blockSummary("layer 2", passMark, failMark);
}

/* ---------------------------------------------------------------- layer 3 --- */

static void runRehashBlock(void)
{
    blockHeader("layer 3: rehashing and stress");
    int passMark = gPassed;
    int failMark = gFailed;

    HashTable ht;
    memset(&ht, 0, sizeof ht);
    int initStatus = htInit(&ht, 4);

    checkInt("htInit(&ht, 4) succeeds", 0, initStatus);

    if (initStatus != 0)
    {
        blockSummary("layer 3", passMark, failMark);
        return;
    }

    checkSize("initial capacity == 4", 4, ht.capacity);

    for (int i = 0; i < 3; i++)
    {
        checkInt("htIncrement(&ht, \"dup\")", 0, htIncrement(&ht, "dup"));
    }

    size_t count = 0;
    checkInt("htGet(&ht, \"dup\", &count) before stress", 0, htGet(&ht, "dup", &count));
    checkSize("dup count == 3 before stress", 3, count);

    size_t uniqueBefore = ht.count;
    size_t failedInserts = 0;

    for (size_t i = 0; i < STRESS_UNIQUE_WORDS; i++)
    {
        char key[KEY_SIZE];

        snprintf(key, sizeof key, "w%zu", i);

        if (htIncrement(&ht, key) != 0)
        {
            failedInserts++;
        }
    }

    checkSize("every stress insert succeeds", 0, failedInserts);
    checkSize("stress unique count grows by 1000", uniqueBefore + STRESS_UNIQUE_WORDS, ht.count);
    checkBool("capacity grew past the initial 4", true, ht.capacity > 4);
    checkBool("capacity covers every unique key", true, ht.capacity >= STRESS_UNIQUE_WORDS);
    checkBool("load factor stays below HT_LOAD_FACTOR_THRESHOLD", true, htLoadFactor(&ht) < HT_LOAD_FACTOR_THRESHOLD);

    checkInt("htGet(&ht, \"dup\", &count) after stress", 0, htGet(&ht, "dup", &count));
    checkSize("dup keeps count 3 through rehashing", 3, count);

    size_t lostKeys = 0;

    for (size_t i = 0; i < STRESS_UNIQUE_WORDS; i++)
    {
        char key[KEY_SIZE];

        snprintf(key, sizeof key, "w%zu", i);

        if (htGet(&ht, key, &count) != 0 || count != 1)
        {
            lostKeys++;
        }
    }

    checkSize("every stress key survives with count 1", 0, lostKeys);
    checkTableInvariants(&ht, "after stress");

    const HashEntry **entries = NULL;
    size_t size = 0;
    checkInt("htCollectEntries succeeds on a filled table", 0, htCollectEntries(&ht, &entries, &size));
    checkBool("collected array is allocated", true, entries != NULL);
    checkSize("collected size == unique count", ht.count, size);

    if (entries != NULL)
    {
        size_t nullEntries = 0;

        for (size_t i = 0; i < size; i++)
        {
            if (entries[i] == NULL)
            {
                nullEntries++;
            }
        }

        checkSize("collected array has no NULL slots", 0, nullEntries);
        free(entries);
    }

    checkInt("htRemove(&ht, \"w0\") after stress", 0, htRemove(&ht, "w0"));
    checkSize("count drops by one after the removal", uniqueBefore + STRESS_UNIQUE_WORDS - 1, ht.count);
    checkBool("removal does not shrink the capacity", true, ht.capacity >= STRESS_UNIQUE_WORDS);

    htFree(&ht);
    blockSummary("layer 3", passMark, failMark);
}

/* ---------------------------------------------------------------- layer 4 --- */

static bool writeTextFile(const char *path, const char *content)
{
    FILE *fp = fopen(path, "w");

    if (fp == NULL)
    {
        return false;
    }

    bool ok = fputs(content, fp) >= 0;

    if (fclose(fp) != 0)
    {
        ok = false;
    }

    return ok;
}

static bool captureTopWords(const HashTable *ht, size_t topN, int *outStatus, char *out, size_t outSize)
{
    size_t used = 0;
    bool ok = false;
    int fds[2] = {-1, -1};
    int savedStdout = -1;

    if (out == NULL || outSize == 0)
    {
        return false;
    }

    out[0] = '\0';

    if (pipe(fds) != 0)
    {
        return false;
    }

    fflush(stdout);
    savedStdout = dup(STDOUT_FILENO);

    if (savedStdout < 0)
    {
        goto cleanup;
    }

    if (dup2(fds[1], STDOUT_FILENO) < 0)
    {
        goto cleanup;
    }

    close(fds[1]);
    fds[1] = -1;

    *outStatus = waPrintTopWords(ht, topN);
    fflush(stdout);

    if (dup2(savedStdout, STDOUT_FILENO) < 0)
    {
        goto cleanup;
    }

    close(savedStdout);
    savedStdout = -1;

    while (used + 1 < outSize)
    {
        ssize_t bytesRead = read(fds[0], out + used, outSize - 1 - used);

        if (bytesRead < 0)
        {
            goto cleanup;
        }

        if (bytesRead == 0)
        {
            break;
        }

        used += (size_t)bytesRead;
    }

    out[used] = '\0';
    ok = true;

cleanup:
    if (fds[1] >= 0)
    {
        close(fds[1]);
    }

    if (fds[0] >= 0)
    {
        close(fds[0]);
    }

    if (savedStdout >= 0)
    {
        if (dup2(savedStdout, STDOUT_FILENO) < 0)
        {
            ok = false;
        }

        close(savedStdout);
    }

    return ok;
}

static void runAnalyzerBlock(void)
{
    blockHeader("layer 4: analyzer, NULL guards, empty input");
    int passMark = gPassed;
    int failMark = gFailed;

    size_t count = 0;
    const HashEntry **entries = NULL;
    size_t size = 0;

    checkInt("htInit(NULL, 0) rejects", -1, htInit(NULL, 0));
    checkDouble("htLoadFactor(NULL) == 0.0", 0.0, htLoadFactor(NULL));
    htFree(NULL);
    passLine("htFree(NULL) is a no-op");

    checkInt("htGet(NULL, \"x\", NULL) rejects", -1, htGet(NULL, "x", NULL));
    count = OUT_COUNT_SENTINEL;
    checkInt("htGet(NULL, \"x\", &count) rejects", -1, htGet(NULL, "x", &count));
    checkSize("rejected htGet leaves *outCount untouched", OUT_COUNT_SENTINEL, count);
    checkInt("htContains(NULL, \"x\") rejects", -1, htContains(NULL, "x"));
    checkInt("htCollectEntries(NULL, ...) rejects", -1, htCollectEntries(NULL, NULL, NULL));
    checkInt("waIndexText(NULL, \"x\") rejects", -1, waIndexText(NULL, "x"));
    checkInt("waIndexFile(NULL, \"x\") rejects", -1, waIndexFile(NULL, "x"));
    checkInt("waPrintTopWords(NULL, 5) rejects", -1, waPrintTopWords(NULL, 5));

    HashTable ht;
    memset(&ht, 0, sizeof ht);
    int initStatus = htInit(&ht, 0);

    checkInt("htInit(&ht, 0) succeeds", 0, initStatus);

    if (initStatus != 0)
    {
        blockSummary("layer 4", passMark, failMark);
        return;
    }

    checkInt("htIncrement(&ht, \"\") rejects", -1, htIncrement(&ht, ""));
    checkInt("htContains on an empty key returns 0", 0, htContains(&ht, ""));
    checkInt("htCollectEntries on an empty table succeeds", 0, htCollectEntries(&ht, &entries, &size));
    checkBool("empty collection sets the array to NULL", true, entries == NULL);
    checkSize("empty collection sets the size to 0", 0, size);

    checkInt("waIndexText(&ht, NULL) rejects", -1, waIndexText(&ht, NULL));
    checkInt("waIndexFile(&ht, NULL) rejects", -1, waIndexFile(&ht, NULL));
    checkInt("waIndexFile(&ht, missing path) rejects", -1, waIndexFile(&ht, "no-such-file.txt"));

    checkInt("waIndexText on \"Hello, hello! C11?\" succeeds", 0, waIndexText(&ht, "Hello, hello! C11?"));
    checkSize("analyzer finds two unique words", 2, ht.count);
    checkInt("htContains(\"hello\") == 1", 1, htContains(&ht, "hello"));
    checkInt("htContains(\"c11\") == 1", 1, htContains(&ht, "c11"));
    checkInt("htContains(\"HELLO\") == 0, keys are lowercased", 0, htContains(&ht, "HELLO"));
    checkInt("htGet(&ht, \"hello\", &count) succeeds", 0, htGet(&ht, "hello", &count));
    checkSize("hello counted twice", 2, count);

    char longWord[2 * WA_MAX_WORD_LEN];

    memset(longWord, 'a', sizeof longWord - 1);
    longWord[sizeof longWord - 1] = '\0';
    checkInt("waIndexText indexes an over-long word", 0, waIndexText(&ht, longWord));

    char truncated[WA_MAX_WORD_LEN];

    memset(truncated, 'a', WA_MAX_WORD_LEN - 1);
    truncated[WA_MAX_WORD_LEN - 1] = '\0';
    checkInt("over-long word is truncated to WA_MAX_WORD_LEN - 1", 1, htContains(&ht, truncated));
    checkInt("htGet(&ht, truncated, &count) succeeds", 0, htGet(&ht, truncated, &count));
    checkSize("over-long word is indexed exactly once", 1, count);
    checkInt("long word tail leaves no residual key", 0, htContains(&ht, "a"));

    checkInt("waIndexText(&ht, \"\") succeeds", 0, waIndexText(&ht, ""));

    /* waIndexFile on real file fixtures (removed below on every path). */
    HashTable fileHt;
    memset(&fileHt, 0, sizeof fileHt);
    int fileInitStatus = htInit(&fileHt, 0);

    checkInt("htInit(&fileHt, 0) succeeds", 0, fileInitStatus);

    if (fileInitStatus == 0)
    {
        bool fixtureWritten = writeTextFile(WA_FILE_FIXTURE_PATH, "Hello, hello!\nC11? cat_dog\n");

        checkBool("file fixture was written", true, fixtureWritten);

        if (fixtureWritten)
        {
            checkInt("waIndexFile indexes a real file", 0, waIndexFile(&fileHt, WA_FILE_FIXTURE_PATH));
            checkSize("file indexing finds four unique words", 4, fileHt.count);
            checkInt("file indexing finds hello", 1, htContains(&fileHt, "hello"));
            checkInt("file indexing finds c11", 1, htContains(&fileHt, "c11"));
            checkInt("file indexing splits cat_dog at underscore", 1, htContains(&fileHt, "cat"));
            checkInt("file indexing indexes the second half of cat_dog", 1, htContains(&fileHt, "dog"));

            count = 0;
            checkInt("htGet(&fileHt, \"hello\", &count) succeeds", 0, htGet(&fileHt, "hello", &count));
            checkSize("hello counted twice in the file", 2, count);

            checkInt("second waIndexFile pass succeeds", 0, waIndexFile(&fileHt, WA_FILE_FIXTURE_PATH));
            checkSize("second pass keeps the unique count", 4, fileHt.count);
            checkInt("htGet(&fileHt, \"hello\", &count) after second pass", 0, htGet(&fileHt, "hello", &count));
            checkSize("second pass accumulates hello count", 4, count);

            fixtureWritten = writeTextFile(WA_FILE_FIXTURE_PATH, "alpha beta");

            checkBool("EOF fixture was written", true, fixtureWritten);

            if (fixtureWritten)
            {
                size_t countBeforeEof = fileHt.count;

                checkInt("waIndexFile indexes a file without a trailing newline", 0,
                         waIndexFile(&fileHt, WA_FILE_FIXTURE_PATH));
                checkInt("word touching EOF is flushed", 1, htContains(&fileHt, "beta"));
                checkInt("word before EOF is indexed", 1, htContains(&fileHt, "alpha"));
                checkSize("both EOF words are indexed", countBeforeEof + 2, fileHt.count);
            }

            char longText[WA_FILE_LONG_CHARS + 16];

            memset(longText, 'Z', WA_FILE_LONG_CHARS);
            memcpy(longText + WA_FILE_LONG_CHARS, " omega\n", 8);

            fixtureWritten = writeTextFile(WA_FILE_FIXTURE_PATH, longText);

            checkBool("long-word fixture was written", true, fixtureWritten);

            if (fixtureWritten)
            {
                char truncatedZ[WA_MAX_WORD_LEN];
                char tooLongZ[WA_MAX_WORD_LEN + 1];
                size_t countBeforeLong = fileHt.count;

                memset(truncatedZ, 'z', WA_MAX_WORD_LEN - 1);
                truncatedZ[WA_MAX_WORD_LEN - 1] = '\0';
                memset(tooLongZ, 'z', WA_MAX_WORD_LEN);
                tooLongZ[WA_MAX_WORD_LEN] = '\0';

                checkInt("waIndexFile handles a word longer than the read buffer", 0,
                         waIndexFile(&fileHt, WA_FILE_FIXTURE_PATH));
                checkInt("long word is truncated to WA_MAX_WORD_LEN - 1", 1, htContains(&fileHt, truncatedZ));
                checkInt("long word leaves no 64-char key", 0, htContains(&fileHt, tooLongZ));
                checkInt("long word keeps the following word", 1, htContains(&fileHt, "omega"));
                checkSize("long word adds exactly two keys", countBeforeLong + 2, fileHt.count);
            }

            fixtureWritten = writeTextFile(WA_FILE_FIXTURE_PATH, "");

            checkBool("empty fixture was written", true, fixtureWritten);

            if (fixtureWritten)
            {
                size_t countBeforeEmpty = fileHt.count;

                checkInt("waIndexFile on an empty file succeeds", 0, waIndexFile(&fileHt, WA_FILE_FIXTURE_PATH));
                checkSize("empty file does not change the unique count", countBeforeEmpty, fileHt.count);
            }
        }

        remove(WA_FILE_FIXTURE_PATH);
        htFree(&fileHt);
    }

    checkInt("waPrintTopWords(&ht, 2) succeeds", 0, waPrintTopWords(&ht, 2));
    checkInt("waPrintTopWords(&ht, 0) succeeds", 0, waPrintTopWords(&ht, 0));

    HashTable topHt;
    memset(&topHt, 0, sizeof topHt);
    int topInitStatus = htInit(&topHt, 0);

    checkInt("htInit(&topHt, 0) succeeds", 0, topInitStatus);

    if (topInitStatus == 0)
    {
        checkInt("htIncrement(&topHt, \"beta\")", 0, htIncrement(&topHt, "beta"));
        checkInt("htIncrement(&topHt, \"alpha\")", 0, htIncrement(&topHt, "alpha"));
        checkInt("htIncrement(&topHt, \"gamma\")", 0, htIncrement(&topHt, "gamma"));
        checkInt("htIncrement(&topHt, \"delta\")", 0, htIncrement(&topHt, "delta"));
        checkInt("htIncrement(&topHt, \"beta\") again", 0, htIncrement(&topHt, "beta"));
        checkInt("htIncrement(&topHt, \"alpha\") again", 0, htIncrement(&topHt, "alpha"));
        checkInt("htIncrement(&topHt, \"gamma\") again", 0, htIncrement(&topHt, "gamma"));
        checkInt("htIncrement(&topHt, \"gamma\") a third time", 0, htIncrement(&topHt, "gamma"));

        char captured[512];
        int topStatus = -99;
        bool capturedOk = captureTopWords(&topHt, 3, &topStatus, captured, sizeof captured);

        checkBool("stdout capture for waPrintTopWords succeeds", true, capturedOk);
        checkInt("waPrintTopWords(&topHt, 3) succeeds", 0, topStatus);
        checkText("waPrintTopWords sorts by count and breaks ties alphabetically",
                  "LIST OF TOP 3 WORDS:\n"
                  "  1. WORD -> gamma;\n"
                  "     COUNT -> 3\n"
                  "  2. WORD -> alpha;\n"
                  "     COUNT -> 2\n"
                  "  3. WORD -> beta;\n"
                  "     COUNT -> 2\n",
                  captured);

        topStatus = -99;
        capturedOk = captureTopWords(&topHt, 0, &topStatus, captured, sizeof captured);
        checkBool("stdout capture for topN == 0 succeeds", true, capturedOk);
        checkInt("waPrintTopWords(&topHt, 0) succeeds", 0, topStatus);
        checkText("waPrintTopWords(&topHt, 0) prints nothing", "", captured);

        htFree(&topHt);
    }

    htFree(&ht);
    checkBool("htFree clears the buckets", true, ht.buckets == NULL);
    htFree(&ht);
    passLine("second htFree is safe");
    checkSize("capacity stays 0 after the second free", 0, ht.capacity);

    blockSummary("layer 4", passMark, failMark);
}

/* ------------------------------------------------------------------ main --- */

static void printUsage(const char *program)
{
    printf("usage: %s [table|collisions|rehash|analyzer] [-v|--verbose]\n", program);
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

    if (only == NULL || strcmp(only, "table") == 0)
    {
        selected = true;

        if (ENABLE_TABLE_BLOCK)
        {
            runTableBlock();
            ranCount++;
        }
        else
        {
            skipBlock("table");
        }
    }

    if (only == NULL || strcmp(only, "collisions") == 0)
    {
        selected = true;

        if (ENABLE_COLLISIONS_BLOCK)
        {
            runCollisionsBlock();
            ranCount++;
        }
        else
        {
            skipBlock("collisions");
        }
    }

    if (only == NULL || strcmp(only, "rehash") == 0)
    {
        selected = true;

        if (ENABLE_REHASH_BLOCK)
        {
            runRehashBlock();
            ranCount++;
        }
        else
        {
            skipBlock("rehash");
        }
    }

    if (only == NULL || strcmp(only, "analyzer") == 0)
    {
        selected = true;

        if (ENABLE_ANALYZER_BLOCK)
        {
            runAnalyzerBlock();
            ranCount++;
        }
        else
        {
            skipBlock("analyzer");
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
