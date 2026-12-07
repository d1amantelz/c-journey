#include "heap.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

static bool isHigherPriority(const Task *a, const Task *b)
{
    if (a->priority > b->priority)
    {
        return true;
    }
    else if (a->priority < b->priority)
    {
        return false;
    }
    else
    {
        if (a->seq < b->seq)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
}

static void sift_up(BinaryHeap *heap)
{
    if (heap == NULL)
    {
        return;
    }

    if (heap->size < 2)
    {
        return;
    }

    size_t i = heap->size - 1;

    while (i > 0)
    {
        size_t parent = (i - 1) / 2;

        if (isHigherPriority(&heap->data[parent], &heap->data[i]))
        {
            break;
        }

        Task tmp = heap->data[i];
        heap->data[i] = heap->data[parent];
        heap->data[parent] = tmp;
        i = parent;
    }
}

static void sift_down(BinaryHeap *heap)
{
    if (heap == NULL)
    {
        return;
    }

    if (heap->size < 2)
    {
        return;
    }

    size_t i = 0;
    size_t left = 2 * i + 1;
    size_t right = 2 * i + 2;
    size_t highestChild;

    while (left < heap->size)
    {
        if (right < heap->size)
        {
            highestChild = (isHigherPriority(&heap->data[left], &heap->data[right])) ? left : right;
        }
        else
        {
            highestChild = left;
        }

        if (isHigherPriority(&heap->data[i], &heap->data[highestChild]))
        {
            break;
        }

        Task tmp = heap->data[i];
        heap->data[i] = heap->data[highestChild];
        heap->data[highestChild] = tmp;
        i = highestChild;
        left = 2 * i + 1;
        right = 2 * i + 2;
    }
}

int heapInit(BinaryHeap *heap, size_t initialCapacity)
{
    if (heap == NULL)
    {
        return -1;
    }

    heap->size = 0;
    heap->capacity = 0;
    heap->data = NULL;

    if (initialCapacity == 0)
    {
        return -1;
    }

    if (initialCapacity > SIZE_MAX / sizeof(Task))
    {
        return -1;
    }

    heap->data = malloc(initialCapacity * sizeof(Task));

    if (heap->data == NULL)
    {
        return -1;
    }

    heap->capacity = initialCapacity;
    return 0;
}

int heapFree(BinaryHeap *heap)
{
    if (heap == NULL)
    {
        return -1;
    }

    free(heap->data);
    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    return 0;
}

int heapPush(BinaryHeap *heap, const Task *task)
{
    if (heap == NULL || task == NULL)
    {
        return -1;
    }

    if (heap->capacity == 0)
    {
        return -1;
    }

    Task cp = *task;

    if (heap->size >= heap->capacity)
    {
        if (heap->capacity > SIZE_MAX / 2)
        {
            return -1;
        }

        size_t newCapacity = heap->capacity * 2;

        if (newCapacity > SIZE_MAX / sizeof(Task))
        {
            return -1;
        }

        Task *tmp = realloc(heap->data, newCapacity * sizeof *heap->data);

        if (tmp == NULL)
        {
            return -1;
        }

        heap->data = tmp;
        heap->capacity = newCapacity;
    }

    heap->data[heap->size] = cp;
    heap->size++;
    sift_up(heap);
    return 0;
}

int heapPop(BinaryHeap *heap, Task *out)
{
    if (heap == NULL || out == NULL)
    {
        return -1;
    }

    if (heap->size == 0)
    {
        return -1;
    }

    *out = heap->data[0];
    heap->data[0] = heap->data[heap->size - 1];
    heap->size--;
    sift_down(heap);
    return 0;
}

int heapPeek(const BinaryHeap *heap, Task *out)
{
    if (heap == NULL || out == NULL)
    {
        return -1;
    }

    if (heap->size == 0)
    {
        return -1;
    }

    *out = heap->data[0];
    return 0;
}

int heapIsEmpty(const BinaryHeap *heap)
{
    if (heap == NULL)
    {
        return -1;
    }

    return heap->size == 0;
}

int heapPrint(const BinaryHeap *heap)
{
    if (heap == NULL)
    {
        return -1;
    }

    printf("\nID | Task name | Priority | Sequence  (size=%zu, capacity=%zu)\n",
           heap->size,
           heap->capacity);

    for (size_t k = 0; k < heap->size; k++)
    {
        printf("%u | %s | %d | %lu\n",
               heap->data[k].id,
               heap->data[k].name,
               heap->data[k].priority,
               heap->data[k].seq);
    }

    return 0;
}
