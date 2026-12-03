# 🎵 Project 07: CLI Music Playlist (Singly Linked List)

> Dynamic singly linked list implementation in pure C (`C99`) featuring isolated heap node allocation (`Track`), `O(1)` head insertion, safe pointer relinking on index/title deletion, `O(1)`-space in-place list reversal, and leak-free memory teardown verified with `AddressSanitizer`.

---

## 🎯 Architecture & Memory Layout

Unlike contiguous dynamic arrays (`char **`), a singly linked list stores each `Track` node independently on the heap and links elements strictly via `next` pointers:

```mermaid
flowchart LR
    subgraph Stack ["Stack (Playlist Descriptor)"]
        PL["head: Track * | size: size_t"]
    end

    subgraph Heap ["Heap (Isolated Track Nodes)"]
        N0["Track 0<br/>next ->"]
        N1["Track 1<br/>next ->"]
        N2["Track 2<br/>next ->"]
        NIL["NULL"]
    end

    PL --> N0 --> N1 --> N2 --> NIL
```

---

## ⚡ Core API & Algorithmic Design

### 1. Internal Node Factory & Initialization (`createTrack`, `playlistInit`)
* `static Track *createTrack(...)` is encapsulated inside `playlist.c`, allocates `sizeof(Track)` bytes, validates `malloc != NULL`, safely copies `title`/`artist` via `snprintf`, and initializes `next = NULL`.
* `playlistInit(Playlist *pl)` initializes `pl->head = NULL` and `pl->size = 0`.

### 2. Head & Tail Insertion (`playlistPushFront`, `playlistPushBack`)
* **`playlistPushFront` (`O(1)`):** Links `newNode->next = pl->head` before updating `pl->head = newNode` to guarantee zero tail loss.
* **`playlistPushBack` (`O(N)`):** Handles empty lists (`pl->head == NULL`) directly; otherwise traverses to the final node (`curr->next != NULL`) and appends `newNode`.

### 3. Linear Search & Node Removal (`playlistFind`, `playlistRemoveAt`, `playlistRemoveByTitle`)
* **`playlistFind`:** Traverses the chain with `strcmp` and returns a pointer to the matching `Track` node or `NULL`.
* **`playlistRemoveAt` & `playlistRemoveByTitle`:** Validates empty-list and out-of-bounds (`index >= pl->size`) conditions, handles head removal separately, and for interior nodes stops one node early (`curr->next`) to bridge `curr->next = toDelete->next` prior to `free(toDelete)`.

### 4. In-Place Reversal (`playlistReverse`)
* **Three-Pointer Traversal (`O(N)` time, `O(1)` extra space):** Reverses all `next` links in a single pass using `prev`, `curr`, and `next`, then updates `pl->head = prev`.

### 5. Safe Teardown (`playlistFree`)
* Saves `Track *temp = curr->next` **before** calling `free(curr)` to prevent `heap-use-after-free`, then resets `pl->head = NULL` and `pl->size = 0`.

---

## 🛠️ Build & Verification

```bash
# Compile with AddressSanitizer (-Wall -Wextra -g -fsanitize=address)
make clean && make

# Run full feature & edge-case showcase
make run
```

### Memory Safety Verification (`AddressSanitizer`)
* Compiler warnings (`-Wall -Wextra`): **0**
* `heap-use-after-free` / buffer errors: **0**
* Memory leaks (`LeakSanitizer`): **0 bytes**
* Process exit code: **0**

---

## 👤 Author
* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Part of:** [C Journey Roadmap](../README.md)
