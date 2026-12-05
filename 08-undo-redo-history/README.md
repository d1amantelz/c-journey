# ↩️ Project 08: CLI Undo / Redo Command History (Doubly Linked List)

> Interactive command history engine written in pure **C (`C11`)** using a **Doubly Linked List** (`prev` / `next` pointers) with a movable `current` cursor, $O(1)$ `Undo`/`Redo` navigation, automatic pruning of stale `Redo` branches, and zero memory leaks verified under `AddressSanitizer` and `UndefinedBehaviorSanitizer`.

---

## 🧩 Architecture & Data Model

```mermaid
flowchart LR
    H["History<br/>head | tail | current | size"] -->|"head"| A["Action A<br/>prev: NULL"]
    A <-->|"next / prev"| B["Action B<br/>[CURRENT]"]
    B <-->|"next / prev"| C["Action C<br/>(pruned on new Push)"]
    H -->|"current"| B
    H -->|"tail"| C
```

### Files
* **`history.h` / `history.c`** — Doubly Linked List core:
  * `historyInit` — initializes empty descriptor (`head = tail = current = NULL`, `size = 0`).
  * `historyPush` — allocates a new `HistoryNode` via internal `static createNode`, prunes and frees all nodes after `current` if `current != tail`, and appends the new action.
  * `historyUndo` / `historyRedo` — $O(1)$ cursor movement along `prev` / `next` with boundary checks (`head == current`, `current == tail`).
  * `historyPrint` — displays the numbered list and highlights the active node with `[CURRENT]`.
  * `historyFree` — traverses from `head`, freeing every node safely via a `temp` pointer.
* **`utils.h` / `utils.c`** — Safe `stdin` input helpers:
  * `getInt` — validates integer input and flushes leftover characters on invalid input (`"abc"`).
  * `getString` — bounded `fgets` with trailing `\n` stripping and `stdin` flush on oversized lines (`> 63` chars).
* **`main.c`** — Interactive CLI menu loop (`New Action`, `Undo`, `Redo`, `Show history`, `Exit`).

---

## ⚙️ Build & Run

```bash
make
./main
```

Compiled with strict flags and sanitizers:
```
gcc -Wall -Wextra -Werror -g -fsanitize=address,undefined main.c history.c utils.c -o main
```

---

## 🧪 Verified Edge Cases
* `Undo` at the oldest action / empty list and `Redo` at the latest action (`NULL == NULL` safe guard).
* Pruning multi-node `Redo` branch on new `Push` after `Undo` (`0` leaks under ASan).
* Non-numeric menu input (`"abc"`) and oversized action strings (`> 63` chars) without buffer overflow or infinite input loops.

---

## 👤 Author
* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Part of:** [C Journey](../README.md)
