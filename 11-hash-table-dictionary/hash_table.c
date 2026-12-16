#include "hash_table.h"

#include <stdlib.h>
#include <string.h>

uint64_t htHashDjb2(const char *key)
{
    if (key == NULL)
    {
        return 0;
    }

    uint64_t hash = 5381;

    while (*key != '\0')
    {
        hash = ((hash << 5) + hash) + (unsigned char)*key;
        key++;
    }

    return hash;
}

int htInit(HashTable *ht, size_t initialCapacity)
{
    if (ht == NULL)
    {
        return -1;
    }

    ht->capacity = 0;
    ht->buckets = NULL;
    ht->collisions = 0;
    ht->count = 0;

    if (initialCapacity == 0)
    {
        initialCapacity = HT_INITIAL_CAPACITY;
    }

    HashEntry **ptr = calloc(initialCapacity, sizeof *ht->buckets);

    if (ptr == NULL)
    {
        return -1;
    }

    ht->capacity = initialCapacity;
    ht->buckets = ptr;
    return 0;
}

void htFree(HashTable *ht)
{
    if (ht == NULL)
    {
        return;
    }

    if (ht->buckets != NULL)
    {
        for (size_t idx = 0; idx < ht->capacity; idx++)
        {
            HashEntry *current = ht->buckets[idx];
            while (current != NULL)
            {
                free(current->key);
                HashEntry *next = current->next;
                free(current);
                current = next;
            }
        }
    }

    free(ht->buckets);
    ht->buckets = NULL;
    ht->capacity = 0;
    ht->collisions = 0;
    ht->count = 0;
}

static int htResize(HashTable *ht, size_t newCapacity)
{
    if (ht == NULL || newCapacity == 0)
    {
        return -1;
    }

    if (ht->capacity > SIZE_MAX / 2)
    {
        return -1;
    }

    if (newCapacity > SIZE_MAX / sizeof *ht->buckets)
    {
        return -1;
    }

    HashEntry **grown;
    grown = calloc(newCapacity, sizeof *grown);

    if (grown == NULL)
    {
        return -1;
    }

    for (size_t idx = 0; idx < ht->capacity; idx++)
    {
        HashEntry *current = ht->buckets[idx];

        while (current != NULL)
        {
            size_t newIdx = current->hash % newCapacity;
            HashEntry *next = current->next;
            current->next = grown[newIdx];
            grown[newIdx] = current;
            current = next;
        }
    }

    free(ht->buckets);
    ht->buckets = grown;
    ht->capacity = newCapacity;
    return 0;
}

int htIncrement(HashTable *ht, const char *key)
{
    if (ht == NULL || ht->buckets == NULL || key == NULL || key[0] == '\0')
    {
        return -1;
    }

    if (ht->capacity == 0)
    {
        return -1;
    }

    int status = 0;
    uint64_t hash = htHashDjb2(key);
    size_t idx = hash % ht->capacity;
    HashEntry *start = ht->buckets[idx];
    HashEntry *new = NULL;
    char *tmp = NULL;

    while (start != NULL)
    {
        if (strcmp(start->key, key) == 0)
        {
            start->count++;
            return 0;
        }
        start = start->next;
    }

    if (((double)ht->count + 1) / (double)ht->capacity >= HT_LOAD_FACTOR_THRESHOLD)
    {
        if (htResize(ht, ht->capacity * 2) < 0)
        {
            status = -1;
            goto cleanup;
        }

        idx = hash % ht->capacity;
    }

    new = malloc(sizeof(HashEntry));
    tmp = malloc(strlen(key) + 1);

    if (new == NULL)
    {
        status = -1;
        goto cleanup;
    }

    if (tmp == NULL)
    {
        status = -1;
        goto cleanup;
    }

    new->next = NULL;
    new->count = 1;
    new->hash = hash;
    strcpy(tmp, key);
    new->key = tmp;

    if (ht->buckets[idx] == NULL)
    {
        ht->buckets[idx] = new;
    }
    else
    {
        new->next = ht->buckets[idx];
        ht->buckets[idx] = new;
        ht->collisions++;
    }

    ht->count++;

    return status;

cleanup:
    free(new);
    free(tmp);
    return status;
}

int htGet(const HashTable *ht, const char *key, size_t *outCount)
{
    if (ht == NULL || key == NULL || outCount == NULL)
        return -1;

    if (ht->buckets == NULL || ht->capacity == 0)
    {
        return -1;
    }

    if (*key == '\0')
    {
        return -1;
    }

    const HashEntry *start = ht->buckets[htHashDjb2(key) % ht->capacity];

    while (start != NULL)
    {
        if (strcmp(start->key, key) == 0)
        {
            *outCount = start->count;
            return 0;
        }
        start = start->next;
    }

    return -1;
}

int htContains(const HashTable *ht, const char *key)
{
    if (ht == NULL || ht->buckets == NULL || ht->capacity == 0 || key == NULL)
    {
        return -1;
    }

    if (*key == '\0')
    {
        return 0;
    }

    const HashEntry *start = ht->buckets[htHashDjb2(key) % ht->capacity];

    while (start != NULL)
    {
        if (strcmp(start->key, key) == 0)
        {
            return 1;
        }
        start = start->next;
    }

    return 0;
}

double htLoadFactor(const HashTable *ht)
{
    if (ht == NULL || ht->capacity == 0)
    {
        return 0.0;
    }

    return (double)ht->count / (double)ht->capacity;
}

int htRemove(HashTable *ht, const char *key)
{
    if (ht == NULL || ht->buckets == NULL || ht->capacity == 0 || key == NULL || key[0] == '\0')
    {
        return -1;
    }

    uint64_t hash = htHashDjb2(key);
    size_t idx = hash % ht->capacity;
    HashEntry *prev = NULL;
    HashEntry *curr = ht->buckets[idx];

    while (curr != NULL)
    {
        if (hash == curr->hash && strcmp(curr->key, key) == 0)
        {
            if (prev == NULL)
            {
                ht->buckets[idx] = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }
            goto cleanup;
        }
        prev = curr;
        curr = curr->next;
    }

    return -1;

cleanup:
    free(curr->key);
    free(curr);
    ht->count--;
    return 0;
}

int htCollectEntries(const HashTable *ht, const HashEntry ***outArray, size_t *outSize)
{
    if (ht == NULL ||
        ht->buckets == NULL ||
        ht->capacity == 0 ||
        outArray == NULL ||
        outSize == NULL)
    {
        return -1;
    }

    if (ht->count == 0)
    {
        *outArray = NULL;
        *outSize = 0;
        return 0;
    }

    const HashEntry **arr;

    if (ht->count > SIZE_MAX / sizeof *arr)
    {
        return -1;
    }

    arr = malloc(ht->count * sizeof(*arr));
    size_t pos = 0;

    if (arr == NULL)
    {
        return -1;
    }

    for (size_t idx = 0; idx < ht->capacity; idx++)
    {
        HashEntry *curr = ht->buckets[idx];
        while (curr != NULL)
        {
            arr[pos++] = curr;
            curr = curr->next;
        }
    }

    *outArray = arr;
    *outSize = ht->count;
    return 0;
}
