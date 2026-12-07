#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include "task.h"
#include <stddef.h>

/* Очередь FIFO фиксированной ёмкости: data[capacity], head — чтение,
   tail — запись, count — текущее число элементов. */
typedef struct
{
    Task *data;
    size_t head;
    size_t tail;
    size_t count;
    size_t capacity;
} RingBuffer;

/* Выделяет data на capacity элементов. 0 — успех. -1 — rb == NULL, capacity == 0,
   capacity * sizeof(Task) переполняет size_t или malloc вернул NULL.
   После отказа буфер остаётся пустым (data == NULL, capacity == 0).
   Не вызывай на буфере, который уже держит память: старое data не освобождается. */
int rbInit(RingBuffer *rb, size_t capacity);

/* Кладёт копию задачи в tail. 0 — успех, -1 — rb == NULL, task == NULL или буфер полон. */
int rbPush(RingBuffer *rb, const Task *task);

/* Забирает задачу из head в *out. 0 — успех, -1 — rb == NULL, out == NULL или буфер пуст. */
int rbPop(RingBuffer *rb, Task *out);

/* Смотрит задачу из head без извлечения. 0 — успех, -1 — rb == NULL, out == NULL или пусто. */
int rbPeek(const RingBuffer *rb, Task *out);

/* 1 — пуст, 0 — есть элементы, -1 — rb == NULL. */
int rbIsEmpty(const RingBuffer *rb);

/* 1 — полон, 0 — есть свободное место, -1 — rb == NULL. */
int rbIsFull(const RingBuffer *rb);

/* Печатает count элементов начиная с head с учётом заворота. 0 — успех, -1 — ошибка */
int rbPrint(const RingBuffer *rb);

/* Освобождает data и обнуляет head, tail, count, capacity. 0 — успех, -1 — rb == NULL.
   Идемпотентна: повторный вызов на уже освобождённом буфере безопасен. */
int rbFree(RingBuffer *rb);

#endif
