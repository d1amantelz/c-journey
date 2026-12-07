#ifndef HEAP_H
#define HEAP_H

#include "task.h"
#include <stddef.h>

/* Бинарная max-heap в плоском массиве: корень в data[0],
   потомки узла i — 2*i + 1 и 2*i + 2, родитель — (i - 1) / 2. */
typedef struct
{
    Task *data;
    size_t size;
    size_t capacity;
} BinaryHeap;

/* Инициализирует пустую кучу и выделяет data на initialCapacity элементов.
   0 — успех. -1 — heap == NULL, initialCapacity == 0, initialCapacity * sizeof(Task)
   переполняет size_t или malloc вернул NULL. После отказа куча остаётся пустой
   (data == NULL, size == 0, capacity == 0), так что heapFree безопасен.
   Не вызывай на куче, которая уже держит память: старое data не освобождается. */
int heapInit(BinaryHeap *heap, size_t initialCapacity);

/* Вставка за O(log N): в конец массива, затем sift_up.
   0 — успех. -1 — heap == NULL, task == NULL, куча не инициализирована (capacity == 0)
   или не удалось вырасти (переполнение удвоения, отказ realloc).
   При отказе куча не меняется: size, capacity и данные прежние, data валиден.
   Требует, чтобы куча была инициализирована через heapInit. */
int heapPush(BinaryHeap *heap, const Task *task);

/* Извлечение за O(log N): корень в *out, последний элемент в корень, sift_down.
   0 — успех. -1 — heap == NULL, out == NULL или куча пуста. */
int heapPop(BinaryHeap *heap, Task *out);

/* Просмотр корня за O(1) без извлечения. 0 — успех.
   -1 — heap == NULL, out == NULL или куча пуста. */
int heapPeek(const BinaryHeap *heap, Task *out);

/* 1 — пусто, 0 — есть элементы, -1 — heap == NULL. */
int heapIsEmpty(const BinaryHeap *heap);

/* Печатает size элементов массива с приоритетами. 0 — успех, -1 — heap == NULL. */
int heapPrint(const BinaryHeap *heap);

/* Освобождает data и обнуляет size, capacity. 0 — успех, -1 — heap == NULL.
   Идемпотентна: повторный вызов на уже освобождённой куче безопасен. */
int heapFree(BinaryHeap *heap);

#endif
