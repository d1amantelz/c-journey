#include "ring_buffer.h"
#include "heap.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAP 5
#define ROUNDS 1000

static Task makeTask(unsigned id, const char *name, int priority)
{
    Task t = {0};
    t.id = id;
    t.priority = priority;
    snprintf(t.name, sizeof t.name, "%s", name);
    return t;
}

/* Правило приоритета из heap.c: сначала priority, при равенстве — меньший seq. */
static int higherOrEqual(const Task *a, const Task *b)
{
    if (a->priority != b->priority)
    {
        return a->priority > b->priority;
    }

    return a->seq <= b->seq;
}

static int heapOrderHolds(const BinaryHeap *heap)
{
    for (size_t i = 1; i < heap->size; i++)
    {
        if (!higherOrEqual(&heap->data[(i - 1) / 2], &heap->data[i]))
        {
            return 0;
        }
    }

    return 1;
}

static void testNullAndUninitialized(void)
{
    RingBuffer rb = {0};
    Task t = makeTask(1, "probe", 5);
    Task out = {0};

    assert(rbInit(NULL, 3) == -1);
    assert(rbInit(&rb, 0) == -1);

    assert(rbPush(NULL, &t) == -1);
    assert(rbPush(&rb, NULL) == -1);
    assert(rbPush(&rb, &t) == -1); /* capacity == 0 */

    assert(rbPop(NULL, &out) == -1);
    assert(rbPop(&rb, NULL) == -1);
    assert(rbPop(&rb, &out) == -1);

    assert(rbPeek(NULL, &out) == -1);
    assert(rbPeek(&rb, NULL) == -1);
    assert(rbPeek(&rb, &out) == -1);

    assert(rbIsEmpty(NULL) == -1);
    assert(rbIsFull(NULL) == -1);

    rbPrint(NULL); /* не должно падать */
    rbFree(NULL);

    printf("ok: NULL-guards и пустая инициализация\n");
}

static void testPushPopFifo(void)
{
    RingBuffer rb = {0};
    Task out = {0};

    assert(rbInit(&rb, CAP) == 0);
    assert(rbIsEmpty(&rb) == 1);
    assert(rbIsFull(&rb) == 0);

    for (unsigned i = 1; i <= CAP; i++)
    {
        Task t = makeTask(i, "task", (int)i);
        assert(rbPush(&rb, &t) == 0);
    }

    assert(rbIsEmpty(&rb) == 0);
    assert(rbIsFull(&rb) == 1);
    assert(rb.count == CAP);

    Task extra = makeTask(99, "overflow", 9);
    assert(rbPush(&rb, &extra) == -1);

    for (unsigned i = 1; i <= CAP; i++)
    {
        assert(rbPop(&rb, &out) == 0);
        assert(out.id == i);
    }
    assert(rbPop(&rb, &out) == -1);
    assert(rb.count == 0);
    assert(rb.head == rb.tail);

    rbFree(&rb);
    printf("ok: push/pop FIFO и отказ при переполнении\n");
}

static void testWrapAround(void)
{
    RingBuffer rb = {0};
    Task out = {0};
    const unsigned expected[3] = {3, 4, 5};

    assert(rbInit(&rb, 3) == 0);
    for (unsigned i = 1; i <= 3; i++)
    {
        Task t = makeTask(i, "wrap", (int)i);
        assert(rbPush(&rb, &t) == 0);
    }

    assert(rbPop(&rb, &out) == 0 && out.id == 1);
    assert(rbPop(&rb, &out) == 0 && out.id == 2);

    for (unsigned i = 4; i <= 5; i++)
    {
        Task t = makeTask(i, "wrap", (int)i);
        assert(rbPush(&rb, &t) == 0);
    }

    assert(rb.head == 2);
    assert(rb.tail == 2);
    assert(rb.count == 3);

    for (size_t k = 0; k < 3; k++)
    {
        assert(rbPop(&rb, &out) == 0);
        assert(out.id == expected[k]);
    }
    assert(rbIsEmpty(&rb) == 1);

    rbFree(&rb);
    printf("ok: заворот head/tail и порядок после него\n");
}

static void testPeekDoesNotConsume(void)
{
    RingBuffer rb = {0};
    Task out = {0};

    assert(rbInit(&rb, 3) == 0);
    Task t = makeTask(7, "peek me", 4);
    assert(rbPush(&rb, &t) == 0);

    assert(rbPeek(&rb, &out) == 0);
    assert(out.id == 7);
    assert(rb.count == 1);

    Task again = {0};
    assert(rbPeek(&rb, &again) == 0);
    assert(again.id == 7);
    assert(rb.count == 1);

    assert(rbPop(&rb, &out) == 0);
    assert(out.id == 7);

    rbFree(&rb);
    printf("ok: peek не забирает элемент\n");
}

static void testPrint(const RingBuffer *rb, const char *tag)
{
    printf("ok: rbPrint (%s)\n", tag);
    rbPrint(rb);
}

static void testStressFifo(void)
{
    RingBuffer rb = {0};
    unsigned next_push = 1;
    unsigned next_expect = 1;
    size_t popped = 0;

    assert(rbInit(&rb, CAP) == 0);

    for (int round = 0; round < ROUNDS; round++)
    {
        while (1)
        {
            Task in = makeTask(next_push, "stress", 1);
            if (rbPush(&rb, &in) != 0)
                break;
            next_push++;
            assert(rb.count <= rb.capacity);
        }

        Task out = {0};
        while (rbPop(&rb, &out) == 0)
        {
            assert(out.id == next_expect);
            next_expect++;
            popped++;
            assert(rb.count <= rb.capacity);
        }

        assert(rb.count == 0);
        assert(rb.head == rb.tail);
    }

    rbFree(&rb);
    printf("ok: стресс %d раундов, %zu задач, FIFO без потерь\n", ROUNDS, popped);
}

static void testFreeIsIdempotent(void)
{
    RingBuffer rb = {0};

    assert(rbInit(&rb, 3) == 0);
    Task t = makeTask(1, "free", 1);
    assert(rbPush(&rb, &t) == 0);

    rbFree(&rb);
    assert(rb.data == NULL);
    assert(rb.capacity == 0);
    assert(rb.count == 0);
    assert(rb.head == 0);
    assert(rb.tail == 0);

    rbFree(&rb);
    assert(rb.data == NULL);

    printf("ok: rbFree идемпотентен\n");
}

static void testOverflowGuard(void)
{
    RingBuffer rb = {0};

    assert(rbInit(&rb, SIZE_MAX) == -1);
    assert(rb.data == NULL);
    assert(rb.capacity == 0);

    assert(rbInit(&rb, SIZE_MAX / sizeof(Task) + 1) == -1);
    assert(rb.data == NULL);

    printf("ok: capacity * sizeof(Task) не переполняется\n");
}

static void testRefusalOnUninitialized(void)
{
    RingBuffer rb;

    memset(&rb, 0xA5, sizeof rb); /* гарантированный мусор вместо случайных нулей */

    assert(rbInit(&rb, 0) == -1);
    assert(rb.data == NULL);
    assert(rb.capacity == 0);
    assert(rb.count == 0);

    assert(rbFree(&rb) == 0);

    printf("ok: отказ rbInit при capacity == 0 оставляет буфер безопасным\n");
}

static void testHeapNullGuards(void)
{
    BinaryHeap heap = {0};

    assert(heapInit(NULL, 4) == -1);
    assert(heapInit(&heap, 0) == -1);
    assert(heap.data == NULL);
    assert(heap.size == 0);
    assert(heap.capacity == 0);

    assert(heapFree(NULL) == -1);
    assert(heapFree(&heap) == 0); /* free(NULL) — легально */
    assert(heap.data == NULL);

    printf("ok: heap NULL-guards и free нулевой кучи\n");
}

static void testHeapInitFree(void)
{
    BinaryHeap heap = {0};

    assert(heapInit(&heap, CAP) == 0);
    assert(heap.data != NULL);
    assert(heap.size == 0);
    assert(heap.capacity == CAP);

    assert(heapFree(&heap) == 0);
    assert(heap.data == NULL);
    assert(heap.size == 0);
    assert(heap.capacity == 0);

    printf("ok: heapInit выделяет data, heapFree обнуляет все поля\n");
}

static void testHeapFreeIsIdempotent(void)
{
    BinaryHeap heap = {0};

    assert(heapInit(&heap, 3) == 0);
    assert(heapFree(&heap) == 0);
    assert(heap.data == NULL);
    assert(heap.size == 0);
    assert(heap.capacity == 0);

    assert(heapFree(&heap) == 0);
    assert(heap.data == NULL);

    printf("ok: heapFree идемпотентен\n");
}

static void testHeapOverflowGuard(void)
{
    BinaryHeap heap;

    assert(heapInit(&heap, SIZE_MAX) == -1);
    assert(heap.data == NULL);
    assert(heap.size == 0);
    assert(heap.capacity == 0);

    assert(heapInit(&heap, SIZE_MAX / sizeof(Task) + 1) == -1);
    assert(heap.data == NULL);

    assert(heapFree(&heap) == 0);

    printf("ok: heap capacity * sizeof(Task) не переполняется\n");
}

static void testHeapRefusalOnUninitialized(void)
{
    BinaryHeap heap;

    memset(&heap, 0xA5, sizeof heap); /* гарантированный мусор вместо случайных нулей */

    assert(heapInit(&heap, 0) == -1);
    assert(heap.data == NULL);
    assert(heap.size == 0);
    assert(heap.capacity == 0);

    assert(heapFree(&heap) == 0);

    printf("ok: отказ heapInit при capacity == 0 оставляет кучу безопасной\n");
}

static void testHeapPushGuards(void)
{
    BinaryHeap heap = {0};
    Task t = makeTask(1, "probe", 3);

    t.seq = 1;

    assert(heapPush(NULL, &t) == -1);
    assert(heapPush(&heap, NULL) == -1);
    assert(heapPush(&heap, &t) == -1); /* capacity == 0 — куча не инициализирована */

    assert(heap.data == NULL);
    assert(heap.size == 0);
    assert(heap.capacity == 0);

    assert(heapInit(&heap, 1) == 0);
    assert(heapPush(&heap, NULL) == -1);
    assert(heap.size == 0);
    assert(heap.capacity == 1);

    heapFree(&heap);
    printf("ok: heapPush отказывает на NULL и неинициализированной куче\n");
}

static void testHeapPushGrowsOnlyWhenFull(void)
{
    BinaryHeap heap = {0};

    assert(heapInit(&heap, 2) == 0);

    for (unsigned i = 1; i <= 8; i++)
    {
        Task t = makeTask(i, "grow", (int)i);
        t.seq = i;
        assert(heapPush(&heap, &t) == 0);
        assert(heap.size == i);

        size_t expected = 2;
        while (expected < i)
        {
            expected *= 2;
        }
        assert(heap.capacity == expected);
    }

    assert(heap.capacity == 8);

    heapFree(&heap);
    printf("ok: heapPush растит ёмкость только при заполнении\n");
}

static void testHeapPushKeepsHeapProperty(void)
{
    BinaryHeap heap = {0};
    const int prio[] = {5, 9, 1, 7, 3, 9, 2, 8};

    assert(heapInit(&heap, 2) == 0);

    for (size_t k = 0; k < sizeof prio / sizeof prio[0]; k++)
    {
        Task t = makeTask((unsigned)k + 1, "job", prio[k]);
        t.seq = (unsigned long)k + 1;
        assert(heapPush(&heap, &t) == 0);
        assert(heap.size == k + 1);
        assert(heapOrderHolds(&heap));
    }

    assert(heap.data[0].priority == 9);
    assert(heap.data[0].seq == 2); /* из двух девяток первой пришла seq 2 */

    heapFree(&heap);
    printf("ok: heapPush держит инвариант max-heap и тай-брейк по seq\n");
}

static void testHeapPushRefusalKeepsHeap(void)
{
    BinaryHeap heap = {0};
    Task t = makeTask(1, "keep", 4);

    t.seq = 1;

    assert(heapInit(&heap, 1) == 0);
    assert(heapPush(&heap, &t) == 0);

    /* белый ящик: имитируем почти исчерпанную ёмкость, чтобы сработал guard удвоения */
    size_t savedSize = heap.size;
    size_t savedCapacity = heap.capacity;
    heap.size = SIZE_MAX / 2 + 1;
    heap.capacity = SIZE_MAX / 2 + 1;

    assert(heapPush(&heap, &t) == -1);
    assert(heap.size == SIZE_MAX / 2 + 1);
    assert(heap.capacity == SIZE_MAX / 2 + 1);

    heap.size = savedSize;
    heap.capacity = savedCapacity;
    assert(heap.size == 1);
    assert(heapOrderHolds(&heap));

    heapFree(&heap);
    printf("ok: отказ heapPush при переполнении ёмкости не портит кучу\n");
}

static void testHeapPushFromOwnData(void)
{
    BinaryHeap heap = {0};
    Task t = makeTask(1, "self", 3);

    t.seq = 1;

    assert(heapInit(&heap, 1) == 0);
    assert(heapPush(&heap, &t) == 0);
    assert(heap.size == heap.capacity);

    /* realloc сдвинет data, поэтому задача обязана быть скопирована до роста */
    assert(heapPush(&heap, &heap.data[0]) == 0);
    assert(heap.size == 2);
    assert(heap.capacity == 2);
    assert(heap.data[0].id == 1);
    assert(heap.data[1].id == 1);

    heapFree(&heap);
    printf("ok: heapPush принимает указатель внутрь своей же data\n");
}

static void testHeapPopGuards(void)
{
    BinaryHeap heap = {0};
    Task out = {0};
    Task t = makeTask(1, "solo", 7);

    t.seq = 1;

    assert(heapPop(NULL, &out) == -1);
    assert(heapPop(&heap, NULL) == -1);
    assert(heapPop(&heap, &out) == -1); /* capacity == 0 */

    assert(heapInit(&heap, 1) == 0);
    assert(heapPop(&heap, &out) == -1); /* пусто */
    assert(heap.size == 0);

    assert(heapPush(&heap, &t) == 0);
    assert(heapPop(&heap, &out) == 0);
    assert(out.id == 1);
    assert(out.priority == 7);
    assert(heap.size == 0);
    assert(heap.capacity == 1);
    assert(heapPop(&heap, &out) == -1);

    heapFree(&heap);
    printf("ok: heapPop отказывает на NULL и пустой куче\n");
}

static void testHeapPopDescendingOrder(void)
{
    BinaryHeap heap = {0};
    const int prio[] = {5, 9, 1, 7, 3, 9, 2, 8};
    Task prev = {0};
    size_t popped = 0;

    assert(heapInit(&heap, 2) == 0);

    for (size_t k = 0; k < sizeof prio / sizeof prio[0]; k++)
    {
        Task t = makeTask((unsigned)k + 1, "job", prio[k]);
        t.seq = (unsigned long)k + 1;
        assert(heapPush(&heap, &t) == 0);
    }

    while (heap.size > 0)
    {
        Task out = {0};
        assert(heapPop(&heap, &out) == 0);
        assert(heapOrderHolds(&heap));

        if (popped > 0)
        {
            assert(out.priority <= prev.priority);
            if (out.priority == prev.priority)
            {
                assert(out.seq > prev.seq);
            }
        }

        prev = out;
        popped++;
    }

    assert(popped == sizeof prio / sizeof prio[0]);
    assert(heapPop(&heap, &prev) == -1);

    heapFree(&heap);
    printf("ok: heapPop выдаёт по убыванию приоритета с тай-брейком по seq\n");
}

static void testHeapPeek(void)
{
    BinaryHeap heap = {0};
    Task out = {0};
    Task t = makeTask(1, "top", 6);

    t.seq = 1;

    assert(heapPeek(NULL, &out) == -1);
    assert(heapPeek(&heap, NULL) == -1);
    assert(heapPeek(&heap, &out) == -1); /* capacity == 0 */

    assert(heapInit(&heap, 3) == 0);
    assert(heapPeek(&heap, &out) == -1); /* пусто */

    Task second = makeTask(2, "lower", 2);
    second.seq = 2;

    assert(heapPush(&heap, &second) == 0);
    assert(heapPush(&heap, &t) == 0);

    assert(heapPeek(&heap, &out) == 0);
    assert(out.id == 1);
    assert(out.priority == 6);
    assert(heap.size == 2);

    heapFree(&heap);
    printf("ok: heapPeek отдаёт корень и не извлекает\n");
}

static void testHeapIsEmpty(void)
{
    BinaryHeap heap = {0};
    Task out = {0};
    Task t = makeTask(1, "only", 5);

    t.seq = 1;

    assert(heapIsEmpty(NULL) == -1);

    assert(heapInit(&heap, 2) == 0);
    assert(heapIsEmpty(&heap) == 1);

    assert(heapPush(&heap, &t) == 0);
    assert(heapIsEmpty(&heap) == 0);

    assert(heapPop(&heap, &out) == 0);
    assert(heapIsEmpty(&heap) == 1);

    heapFree(&heap);
    printf("ok: heapIsEmpty отражает размер кучи\n");
}

static void testHeapPrint(void)
{
    BinaryHeap heap = {0};
    Task t = makeTask(1, "print", 3);

    t.seq = 1;

    assert(heapPrint(NULL) == -1);

    assert(heapInit(&heap, 2) == 0);
    assert(heapPrint(&heap) == 0); /* только шапка */

    assert(heapPush(&heap, &t) == 0);
    assert(heapPrint(&heap) == 0);

    heapFree(&heap);
    printf("ok: heapPrint не падает на пустой и непустой куче\n");
}

int main(void)
{
    printf("== ring_buffer tests ==\n");

    testNullAndUninitialized();
    testPushPopFifo();
    testWrapAround();
    testPeekDoesNotConsume();

    RingBuffer demo = {0};
    assert(rbInit(&demo, 4) == 0);
    for (unsigned i = 1; i <= 3; i++)
    {
        Task t = makeTask(i, i == 1 ? "uart rx" : (i == 2 ? "timer" : "button"), 10 - (int)i);
        assert(rbPush(&demo, &t) == 0);
    }
    Task out = {0};
    assert(rbPop(&demo, &out) == 0);
    Task fourth = makeTask(4, "log flush", 1);
    assert(rbPush(&demo, &fourth) == 0);
    testPrint(&demo, "после заворота");
    rbFree(&demo);

    testStressFifo();
    testFreeIsIdempotent();
    testOverflowGuard();
    testRefusalOnUninitialized();

    printf("== heap tests ==\n");

    testHeapNullGuards();
    testHeapInitFree();
    testHeapFreeIsIdempotent();
    testHeapOverflowGuard();
    testHeapRefusalOnUninitialized();
    testHeapPushGuards();
    testHeapPushGrowsOnlyWhenFull();
    testHeapPushKeepsHeapProperty();
    testHeapPushRefusalKeepsHeap();
    testHeapPushFromOwnData();
    testHeapPopGuards();
    testHeapPopDescendingOrder();
    testHeapPeek();
    testHeapIsEmpty();
    testHeapPrint();

    printf("== all tests passed (ring_buffer + heap) ==\n");
    return 0;
}
