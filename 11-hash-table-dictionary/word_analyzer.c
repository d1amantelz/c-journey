#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "word_analyzer.h"

#define MIN(a, b) (((a) < (b)) ? (a) : (b))

static int comparator(const void *a, const void *b)
{
    const HashEntry *x = *((const HashEntry *const *)a);
    const HashEntry *y = *((const HashEntry *const *)b);

    if (x->count > y->count)
    {
        return -1;
    }
    else if (x->count < y->count)
    {
        return 1;
    }
    else
    {
        return strcmp(x->key, y->key);
    }
}

static void terminateWord(char *buffer, size_t len)
{
    buffer[len] = '\0';
}

int waIndexText(HashTable *ht, const char *text)
{
    if (ht == NULL || text == NULL)
    {
        return -1;
    }

    char word[WA_MAX_WORD_LEN];
    size_t len = 0;
    const char *p = text;

    while (*p != '\0')
    {
        unsigned char ch = (unsigned char)*p;

        if (isalnum(ch) != 0)
        {
            if (len < (WA_MAX_WORD_LEN - 1))
            {
                word[len++] = (char)tolower(ch);
            }
        }
        else
        {
            if (len > 0)
            {
                terminateWord(word, len);
                if (htIncrement(ht, word) != 0)
                {
                    return -1;
                }
            }

            len = 0;
        }
        p++;
    }

    if (len > 0)
    {
        terminateWord(word, len);
        if (htIncrement(ht, word) != 0)
        {
            return -1;
        }
    }

    return 0;
}

int waIndexFile(HashTable *ht, const char *filepath)
{
    if (ht == NULL || filepath == NULL)
    {
        return -1;
    }

    char word[WA_MAX_WORD_LEN];
    int status = 0;
    size_t len = 0;
    FILE *fp = fopen(filepath, "r");

    if (fp == NULL)
    {
        return -1;
    }

    int c;

    while ((c = fgetc(fp)) != EOF)
    {
        unsigned char ch = (unsigned char)c;
        if (isalnum(ch) != 0)
        {
            if (len < (WA_MAX_WORD_LEN - 1))
            {
                word[len++] = (char)tolower(ch);
            }
        }
        else
        {
            if (len > 0)
            {
                terminateWord(word, len);
                if (htIncrement(ht, word) != 0)
                {
                    status = -1;
                    goto cleanup;
                }
            }

            len = 0;
        }
    }

    if (ferror(fp))
    {
        status = -1;
        goto cleanup;
    }

    if (len > 0)
    {
        terminateWord(word, len);
        if (htIncrement(ht, word) != 0)
        {
            status = -1;
            goto cleanup;
        }
    }

cleanup:
    if (fclose(fp) == EOF)
    {
        status = -1;
    }
    return status;
}

int waPrintTopWords(const HashTable *ht, size_t topN)
{
    if (ht == NULL)
    {
        return -1;
    }

    if (topN == 0)
    {
        return 0;
    }

    const HashEntry **arr = NULL;
    int status = 0;
    size_t size = 0;
    size_t limit;

    if (htCollectEntries(ht, &arr, &size) < 0)
    {
        status = -1;
        goto cleanup;
    }

    if (size == 0)
    {
        status = 0;
        goto cleanup;
    }

    qsort(arr, size, sizeof(arr[0]), comparator);
    limit = MIN(topN, size);

    printf("LIST OF TOP %zu WORDS:\n", limit);
    for (size_t idx = 0; idx < limit; idx++)
    {
        printf("  %zu. WORD -> %s;\n     COUNT -> %zu\n", idx + 1, arr[idx]->key, arr[idx]->count);
    }

cleanup:
    free(arr);
    return status;
}
