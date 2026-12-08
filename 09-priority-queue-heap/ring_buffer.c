#include "ring_buffer.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int rbInit(RingBuffer *rb, size_t capacity)
{
    if (rb == NULL)
    {
        return -1;
    }

    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->capacity = 0;
    rb->data = NULL;

    if (capacity == 0)
    {
        return -1;
    }

    if (capacity > SIZE_MAX / sizeof(Task))
    {
        return -1;
    }

    rb->data = malloc(capacity * sizeof(Task));

    if (rb->data == NULL)
    {
        return -1;
    }

    rb->capacity = capacity;
    return 0;
}

int rbPush(RingBuffer *rb, const Task *task)
{
    if (rb == NULL || task == NULL)
    {
        return -1;
    }

    if (rb->count == rb->capacity)
    {
        return -1;
    }

    rb->data[rb->tail] = *task;
    rb->count++;
    rb->tail = (rb->tail + 1) % rb->capacity;
    return 0;
}

int rbPop(RingBuffer *rb, Task *out)
{
    if (rb == NULL || out == NULL)
    {
        return -1;
    }

    if (rb->count == 0)
    {
        return -1;
    }

    *out = rb->data[rb->head];
    rb->head = (rb->head + 1) % rb->capacity;
    rb->count--;
    return 0;
}

int rbPrint(const RingBuffer *rb)
{
    if (rb == NULL)
    {
        return -1;
    }

    printf("\nRing buffer: head=%zu, tail=%zu, count=%zu, capacity=%zu\n",
           rb->head,
           rb->tail,
           rb->count,
           rb->capacity);
    printf("%-4s %-24s %-8s %s\n", "ID", "Name", "Priority", "Seq");

    if (rb->count == 0)
    {
        printf("(empty)\n");
        return 0;
    }

    for (size_t k = 0; k < rb->count; k++)
    {
        size_t idx = (k + rb->head) % rb->capacity;
        printf("%-4u %-24.24s %-8d %lu\n",
               rb->data[idx].id,
               rb->data[idx].name,
               rb->data[idx].priority,
               rb->data[idx].seq);
    }

    return 0;
}

int rbIsEmpty(const RingBuffer *rb)
{
    if (rb == NULL)
    {
        return -1;
    }

    return rb->count == 0;
}

int rbIsFull(const RingBuffer *rb)
{
    if (rb == NULL)
    {
        return -1;
    }

    return rb->count == rb->capacity;
}

int rbPeek(const RingBuffer *rb, Task *out)
{
    if (rb == NULL || out == NULL)
    {
        return -1;
    }

    if (rb->count == 0)
    {
        return -1;
    }

    *out = rb->data[rb->head];
    return 0;
}

int rbFree(RingBuffer *rb)
{
    if (rb == NULL)
    {
        return -1;
    }

    free(rb->data);
    rb->data = NULL;
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->capacity = 0;
    return 0;
}
