#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "word_analyzer.h"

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

/* TODO (Слой 4): fopen / fgets в буфер / waIndexText / fclose на всех путях выхода. */
int waIndexFile(HashTable *ht, const char *filepath)
{
    (void)ht;
    (void)filepath;
    return -1;
}

/* TODO (Слой 4): htCollectEntries, qsort по count убыв. и strcmp возр., печать до topN, free. */
int waPrintTopWords(const HashTable *ht, size_t topN)
{
    (void)ht;
    (void)topN;
    return -1;
}
