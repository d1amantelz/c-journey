# 💻 C Journey: From Bare Metal to Clean Architecture

> Systematic, hands-on learning roadmap of low-level systems programming in C (`C99`/`C11`), focusing on memory management, pointer arithmetic, data structures, and CLI software design.

---

## 🚀 Projects Overview

| # | Project | Key Concepts | Status |
|---|---|---|:---:|
| `01` | [**CLI To-Do List**](./01-todo-list) | Fixed-size 2D arrays, strings (`fgets`, `strcspn`), CLI state loop, pass-by-pointer | ✅ Completed |
| `02` | [**CLI Phonebook**](./02-phonebook) | Structures (`struct`), record search by substring (`strstr`), record deletion & memory shifting | ✅ Completed |
| `03` | [**CLI Expense Tracker**](./03-expense-tracker) | Dynamic arrays on heap (`malloc`, safe `realloc(temp)`, `free`), `enum` categories, CSV tokenizer (`strtok`), Snapshot State Dump persistence | ✅ Completed |
| `04` | [**Text RPG: Moonlit Echoes**](./04-text-rpg) | Finite State Machine (FSM), dynamic player inventory on heap (`malloc`/`realloc`), modular 6-module architecture (`.h`/`.c` + `Makefile`), custom serialization (`Save/Load`), turn-based combat with crits & RNG evasion, ANSI color UI | ✅ Completed |
| `05` | [**CLI String Processor**](./05-string-processor) | Direct pointer arithmetic (no `<string.h>`), two-pointer in-place mutations (reverse, trim), manual `strstr` with dual scouts, FSM text statistics analyzer, CLI flag dispatcher (`argc`/`argv`) | ✅ Completed |
| `06` | [**Dynamic 2D String Array**](./06-dynamic-string-array) | Two-level dynamic heap (`char **`), geometric capacity doubling, $O(1)$ in-place pointer swapping sort, index compaction on delete, two-stage deep teardown | ✅ Completed |
| `07` | [**CLI Playlist (Linked List)**](./07-linked-list-playlist) | Singly Linked List (`Track *next`), dynamic node allocation, $O(1)$ head insertion, node deletion by index/title, in-place three-pointer reversal, `AddressSanitizer` clean | ✅ Completed |
| `08` | [**CLI Undo / Redo History**](./08-undo-redo-history) | Doubly Linked List (`prev` / `next`), $O(1)$ `Undo`/`Redo` cursor navigation, `Redo` branch pruning on new `Push`, safe `stdin` input module (`utils.c`), `ASan + UBSan` clean | ✅ Completed |
| `09` | [**Priority Task Planner (Ring Buffer + Heap)**](./09-priority-queue-heap) | Fixed-capacity ring buffer (`head` / `tail` / `count`), binary max-heap in a flat array (`siftUp` / `siftDown`), geometric `realloc` growth, `(priority DESC, seq ASC)` ordering, loss-free `peek -> push -> pop` transfer, `ASan + UBSan` clean | ✅ Completed |
| `10` | [**Expression Calculator (Infix → RPN → Result)**](./10-rpn-calculator) | FSM lexer (`expectOperand` + paren balance), Dijkstra shunting-yard (`TokenStack`, precedence + left associativity), RPN evaluator, dynamic `TokenList` / `TokenStack` (`realloc ×2`), unified `CalcStatus` error contract, `ASan + UBSan` clean | ✅ Completed |
| `11` | [**Hash Table Dictionary & Word Frequency Analyzer**](./11-hash-table-dictionary) | Separate chaining hash table, `djb2` hash, cached hashes, dynamic rehashing at load factor `0.75`, deep-copied heap keys, text/file tokenization, top-N ranking with alphabetical tie-break, `ASan + UBSan` clean | ✅ Completed |
| `12` | [**BST Autocomplete & Index**](./12-bst-autocomplete) | Unbalanced BST, pointer-to-pointer (`BstNode **`) insert/remove, 2-child `in-order successor` key transfer, prefix autocomplete with `strncmp` branch pruning, `in-order` print & idempotent `post-order` destroy, `-fanalyzer` + `ASan/UBSan` clean | ✅ Completed |

---

## 🛠️ Tech Stack & Core Competencies
* **Language:** Pure C (`C99` / `C11`)
* **Compilers:** `gcc` (strict flags: `-std=c11 -Wall -Wextra -Werror -pedantic -g`, `ASan` + `UBSan`)
* **Memory Model:** Stack vs Heap, `malloc`, `realloc`, `free`, memory safety and leak prevention
* **Data Structures:** Dynamic vectors, ring buffers, binary heaps, binary search trees (BST), nested structures, enums with `COUNT` sentinels
* **I/O & Persistence:** Robust user input handlers (`getInt`, `getString`), CSV serialization, file streams (`fopen`, `fclose`, `fprintf`, `fgets`)
* **Architectures:** Finite State Machine (FSM), modular multi-file structure

---

## ⚙️ Quick Start

Projects `04–12` ship with a `Makefile`; the latest one (`12`) also enables `ASan`/`UBSan`:

```bash
cd 12-bst-autocomplete
make strict # clean build with -O2 and -fanalyzer
make test   # run the colored test suite (152 checks)
make clean  # remove binary, objects and dependency files
```

Projects `01–03` are single-file builds:

```bash
cd 03-expense-tracker
gcc -std=c11 -Wall -Wextra -Werror main.c -o main
./main
```

---

## 👤 Author
* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Goal:** Building solid low-level foundations toward Embedded Systems & Robotics.
