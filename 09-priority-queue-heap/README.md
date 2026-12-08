# 🗂️ Project 09: Priority Task Planner (Ring Buffer + Binary Heap)

> Two-stage task pipeline in pure **C (`C11`)**: a fixed-capacity **ring buffer** as the receiver and a dynamically growing **binary max-heap** as the priority planner. Strict `(priority DESC, seq ASC)` ordering, `O(log N)` insertion and execution, geometric capacity doubling via a safe `realloc(tmp)` pattern, and zero leaks verified under `AddressSanitizer` and `UndefinedBehaviorSanitizer`.

---

## 🧩 Architecture & Data Model

```mermaid
flowchart LR
    subgraph Receiver ["RingBuffer (fixed capacity = 5)"]
        R["data: Task*<br/>head | tail | count | capacity"]
    end
    subgraph Planner ["BinaryHeap (capacity x2 on growth)"]
        H["data: Task*<br/>size | capacity"]
    end
    R -->|"rbPeek -> heapPush -> rbPop"| H
```

The transfer uses a read-then-commit order: the task is first copied into the planner, and only a successful `heapPush` releases it from the receiver. A refused `realloc` therefore never loses a task.

Every module shares one payload type, `Task`:

| Field | Type | Purpose |
|---|---|---|
| `id` | `unsigned` | Unique number assigned by `main.c` on add |
| `name` | `char[MAX_BUFFER_SIZE]` | Task description (`MAX_BUFFER_SIZE = 64`) |
| `priority` | `int` | Higher value wins (`1..10` in the CLI) |
| `seq` | `unsigned long` | Monotonic arrival counter, breaks priority ties |

Heap ordering invariant: a parent is never lower than its children by `(priority DESC, seq ASC)`, so equal priorities are executed in arrival order.

---

## 🗃️ Files

* **`task.h`** — shared payload `Task` and `MAX_BUFFER_SIZE`.
* **`ring_buffer.h` / `ring_buffer.c`** — FIFO receiver:
  * `rbInit` — allocates `data[capacity]`, rejects `0`, `NULL` and `capacity * sizeof(Task)` overflow.
  * `rbPush` / `rbPop` / `rbPeek` — `O(1)` tail write, head read, head inspection.
  * `rbIsEmpty` / `rbIsFull` — explicit state predicates (`count` removes the empty-vs-full ambiguity of `head == tail`).
  * `rbPrint` — ordered dump from `head` with wrap-around, `O(count)`.
  * `rbFree` — idempotent teardown (`data = NULL`, indices and capacity reset).
* **`heap.h` / `heap.c`** — priority planner:
  * `heapInit` — allocates the initial array, rejects invalid capacities and overflow.
  * `heapPush` — `O(log N)` insert: copy the task, grow by `x2` if full, append, `siftUp`.
  * `heapPop` — `O(log N)` extract: root to `*out`, last element into the root, `siftDown`.
  * `heapPeek` — `O(1)` root inspection.
  * `heapIsEmpty`, `heapPrint`, `heapFree` — predicates, level-ordered dump and idempotent teardown.
  * Internal `static siftUp` / `siftDown` / `isHigherPriority` keep the `(priority DESC, seq ASC)` invariant.
* **`utils.h` / `utils.c`** — safe `stdin` helpers:
  * `getInt` — returns the value, `0` on `EOF`, `-1` on non-numeric input, and always drains the rest of the line.
  * `getString` — bounded `fgets` with `\n` stripping and leftover flush on oversized lines.
* **`main.c`** — interactive CLI (`printTask` keeps task formatting in one place).
* **`tests/test_main.c`** — 9 ring buffer tests plus 15 heap tests (guards, wrap-around, growth, aliasing, tie-break, randomized stress).

---

## ⚙️ Build & Run

```bash
make        # strict flags + AddressSanitizer + UndefinedBehaviorSanitizer
make run    # build and launch the CLI
make test   # build and run the assert-based test suite
make clean  # remove binary, objects and dependency files
```

Compiled with strict flags and sanitizers:
```
gcc -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined
```

---

## 🖥️ CLI Menu

| Item | Action |
|---|---|
| `1` | Add a task to the receiver (name + priority `1..10`) |
| `2` | Move one task to the planner (`rbPeek -> heapPush -> rbPop`) |
| `3` | Move all tasks to the planner |
| `4` | Execute the highest-priority task (`heapPop`) |
| `5` | Peek at the next tasks (`rbPeek` + `heapPeek`) |
| `6` | Show both queues (`rbPrint` + `heapPrint`) |
| `0` | Exit (frees both structures) |

Example dump:

```
Heap: size=3, capacity=4
ID   Name                     Priority Seq
2    Timer tick               9        2
1    UART RX                  7        1
3    Log flush                2        3
```

---

## 🧪 Verified Edge Cases
* `EOF` at any prompt exits cleanly; a non-numeric menu item reported as invalid input instead of terminating the loop.
* Empty or `EOF` task name rejected; priority outside `1..10` rejected without consuming `id`/`seq`.
* Full receiver reports a dedicated message before asking for name and priority — no data loss, counters unchanged.
* Single and bulk transfer refuse gracefully when `heapPush` cannot grow the array (task stays in the receiver).
* `heapPush(&heap, &heap.data[k])` aliasing: the task is copied before `realloc` can move the buffer.
* `capacity * sizeof(Task)` overflow rejected in both `rbInit` and `heapInit`.
* Wrap-around `head`/`tail`, idempotent `Free`, and 1000-round randomized FIFO stress (`5000` tasks) — `ASan`/`UBSan` clean.

---

## ⏱️ Complexity

| Operation | Structure | Time |
|---|---|---|
| `rbPush` / `rbPop` / `rbPeek` | `RingBuffer` | `O(1)` |
| `heapPush` | `BinaryHeap` | `O(log N)` amortized (plus `O(N)` on rare growth) |
| `heapPop` | `BinaryHeap` | `O(log N)` |
| `heapPeek` | `BinaryHeap` | `O(1)` |

---

## 👤 Author
* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Part of:** [C Journey](../README.md)
