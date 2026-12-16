#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stddef.h>
#include <stdint.h>

/* Начальное число бакетов, если htInit получил initialCapacity == 0. */
#define HT_INITIAL_CAPACITY 16

/* Порог коэффициента заполнения, после которого запускается рехэшинг. */
#define HT_LOAD_FACTOR_THRESHOLD 0.75

/* Узел цепочки бакета: глубоко скопированный ключ, кэш хэша, частота. */
typedef struct HashEntry
{
    char *key;
    uint64_t hash;
    size_t count;
    struct HashEntry *next;
} HashEntry;

/* Хэш-таблица с разрешением коллизий методом цепочек. */
typedef struct
{
    HashEntry **buckets;
    size_t capacity;
    size_t count;
    size_t collisions;
} HashTable;

/* djb2 от ключа; NULL даёт 0. */
uint64_t htHashDjb2(const char *key);

/* calloc массива бакетов; initialCapacity == 0 -> HT_INITIAL_CAPACITY. 0 / -1. */
int htInit(HashTable *ht, size_t initialCapacity);

/* Освобождает все узлы и бакеты, обнуляет структуру; идемпотентна. */
void htFree(HashTable *ht);

/* Увеличивает частоту слова, при необходимости создаёт узел и рехэширует. 0 / -1. */
int htIncrement(HashTable *ht, const char *key);

/* Частота ключа в *outCount. 0 / -1 (NULL, пустой ключ, ключ не найден). */
int htGet(const HashTable *ht, const char *key, size_t *outCount);

/* Предикат наличия: 1 — есть, 0 — нет, -1 — ошибка (NULL). */
int htContains(const HashTable *ht, const char *key);

/* Удаляет ключ вместе с узлом. 0 / -1 (NULL, ключ не найден). */
int htRemove(HashTable *ht, const char *key);

/* count / capacity; 0.0 при ht == NULL или capacity == 0. */
double htLoadFactor(const HashTable *ht);

/* Собирает указатели на все узлы в массив размера ht->count; free() — на вызывающем. */
int htCollectEntries(const HashTable *ht, const HashEntry ***outArray, size_t *outSize);

#endif
