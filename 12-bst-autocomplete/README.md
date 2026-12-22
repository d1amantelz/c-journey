# 🔎 Project 12: BST Autocomplete

> Classic **binary search tree** in pure **C (`C11`)**: heap-allocated nodes store deep-copied string keys, and the interactive CLI works as a word autocomplete — exact lookup, prefix suggestions, alphabetical listing, and node removal (0, 1, or 2 children through the in-order successor). Suggestions walk the tree in order with branch pruning and respect an output limit — `152` checks under `ASan` + `UBSan` clean.

---

## 🧩 Architecture & Data Model

```mermaid
flowchart LR
    CLI["main.c<br/>interactive menu"] --> BST["bst<br/>bstInsert / bstContains / bstRemove"]
    BST --> T["BstTree<br/>root + count"]
    T --> N["BstNode<br/>key + left + right"]
    CLI --> SUG["bstSuggestPrefix<br/>bstSuggestNode (in-order + pruning)"]
    SUG --> T
    CLI --> PR["bstPrintInOrder<br/>in-order traversal"]
    PR --> T
    CLI --> D["bstDestroy<br/>destroyNode (post-order)"]
    D --> N
```

`BstTree` (`bst.h`):

| Field | Type | Purpose |
|---|---|---|
| `root` | `BstNode *` | Root of the tree (`NULL` for an empty tree) |
| `count` | `size_t` | Number of unique keys currently stored |

`BstNode` (`bst.h`):

| Field | Type | Purpose |
|---|---|---|
| `key` | `char *` | Deep-copied heap string (`free` on removal/destroy) |
| `left` | `BstNode *` | Subtree with keys `< key` |
| `right` | `BstNode *` | Subtree with keys `> key` |

### Contracts (`bst.h`)

* **`bstInit`** — sets `root = NULL`, `count = 0`; `NULL` is a no-op.
* **`bstInsert`** — inserts a heap copy of `key`; returns `0` on success, `1` if the key already exists, `-1` on invalid arguments (`NULL`, empty string) or allocation failure.
* **`bstContains`** — exact search; `false` for `NULL` tree, `NULL`/empty key, or a missing word.
* **`bstRemove`** — removes a node with 0, 1, or 2 children (two children are handled via the in-order successor) and frees the old key plus the node; returns `0` removed, `1` not found, `-1` invalid arguments.
* **`bstSuggestPrefix`** — fills `outKeys` with pointers to stored words starting with `prefix` in lexicographic order (in-order traversal with branch pruning by `strncmp`), at most `maxOut` entries; empty `prefix` matches all words; returns the number of written pointers (`0` for `NULL` arguments or `maxOut == 0`).
* **`bstPrintInOrder`** — prints every word in alphabetical order (in-order traversal).
* **`bstDestroy`** — frees all nodes and keys in post-order and zeroes the tree; `NULL` is a no-op, the call is idempotent.

---

## 🗃️ Files

* **`bst.h` / `bst.c`** — tree node, tree handle, insert/contains/remove, prefix suggestions, in-order printing, destructive teardown.
* **`main.c`** — interactive CLI menu (`1` add word, `2` find exact word, `3` suggest by prefix, `4` remove word, `5` show all words, `6` clear tree, `0` exit). Input is read safely via `fgets` with leftover flushing.
* **`tests/test_main.c`** — 152 colored checks across three named layers (`tree`, `prefix`, `remove`) with compact output by default and `-v` / `--verbose` for the full log. Checks cover `NULL` guards, key copying, BST ordering invariants, prefix pruning and `maxOut` limits, all removal cases, and destroy idempotency.
* **`Makefile`** — targets `all`, `run`, `test`, `strict`, `debug`, `clean`.

---

## ⚙️ Build & Run

```bash
make        # build CLI with ASan + UBSan
make run    # build and launch the interactive CLI
make test   # run all 152 checks (compact output)
make strict # clean + rebuild with -O2 and -fanalyzer
make debug  # clean + rebuild with -O0 -g for gdb
make clean  # remove binary, objects and .d files
```

Base compiler flags:

```
gcc -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined
```

The `Makefile` additionally enables `-Wconversion -Wshadow -Wjump-misses-init -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wvla -Wformat=2 -Wwrite-strings -Wcast-qual`.

Test suite: `tree 35/35`, `prefix 34/34`, `remove 83/83` — `152 checks passed, 0 failed`.

Individual layers:

```bash
./tests/test_main tree
./tests/test_main prefix -v
./tests/test_main remove
```

---

## 🖥️ CLI

| Item | Action |
|---|---|
| `1` | Add a word (duplicates are reported, not inserted) |
| `2` | Find an exact word |
| `3` | Suggest words by prefix (up to `16` matches) |
| `4` | Remove a word |
| `5` | Print all words in alphabetical order |
| `6` | Clear the whole tree |
| `0` | Free the tree and exit |

Example session:

```
--- BST autocomplete ---
1. Add a word
2. Find an exact word
3. Suggest by prefix
4. Remove a word
5. Show all words
6. Clear the tree
0. Exit
choice: 1
word: apple
'apple' added (words: 1)

choice: 1
word: apricot
'apricot' added (words: 2)

choice: 1
word: app
'app' added (words: 3)

choice: 3
prefix: ap
suggestions (3):
  app
  apple
  apricot

choice: 2
word: apple
'apple' found

choice: 4
word: app
'app' removed (words: 2)

choice: 5

words:
apple
apricot

choice: 0

bye
```

---

## 🧪 Verified Edge Cases

* `NULL` tree, `NULL` key, and empty string across `bstInit`, `bstInsert`, `bstContains`, `bstRemove`, `bstSuggestPrefix`, `bstPrintInOrder`, `bstDestroy`.
* Duplicate insertion keeps `count` unchanged and returns `1`.
* Stored key is a heap copy: mutating the caller's buffer after insert does not change the tree.
* BST ordering invariant (`low < key < high`) and `count` matching the node walk are checked after every modification.
* Prefix pruning: `ap`, `app`, `ban`, missing `z`; empty prefix returns all words with and without `maxOut` truncation; `maxOut == 0` and `NULL` arguments leave `outKeys` untouched.
* Removal of leaf, one-child, two-children (in-order successor), and root nodes; draining the tree to `count == 0`; re-inserting after drain.
* `bstDestroy` nulls `root`, zeroes `count`, is idempotent, and `bstInsert` works again after re-initialization.

---

## ⚠️ Unbalanced Tree Limitation

This is a plain BST without balancing (no AVL/red-black rotations). Keys inserted in sorted order (e.g. `a, b, c, ...`) degenerate it into a linked list of height `N`: search, insertion, removal, and suggestions drop from `O(log n)` average to `O(n)` worst case, and the recursive traversals (`bstSuggestNode`, `bstPrintNode`, `destroyNode`) consume stack proportional to tree height — a long enough sorted input can overflow the stack. Good enough for the CLI and sorted user words; balanced trees are the next step if this becomes a library.

---

## ⏱️ Complexity

| Operation | Average | Worst case | Notes |
|---|---|---|---|
| `bstInsert` | `O(h)` | `O(n)` | One `strcmp` per level plus heap copy of the key |
| `bstContains` | `O(h)` | `O(n)` | Iterative descent |
| `bstRemove` | `O(h)` | `O(n)` | Two children: walks to the in-order successor |
| `bstSuggestPrefix` | `O(h + k)` | `O(n)` | `k` emitted words within `maxOut`, pruning cuts non-matching branches |
| `bstPrintInOrder` | `O(n)` | `O(n)` | Recursive in-order |
| `bstDestroy` | `O(n)` | `O(n)` | Post-order, recursive |

---

## 👤 Author

* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Part of:** [C Journey](../README.md)
