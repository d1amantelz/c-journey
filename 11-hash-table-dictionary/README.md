# 🗂️ Project 11: Hash Table Dictionary & Word Frequency Analyzer

> Classic **separate-chaining hash table** in pure **C (`C11`)**: a `djb2` hash maps string keys to a `calloc`-allocated bucket array, collisions live in singly linked chains, and the table doubles its capacity at load factor `0.75`. A word analyzer tokenizes lines and files into lower-case keys, while the interactive CLI exposes indexing, lookup, removal, top-N ranking, and live statistics — `189` checks under `ASan` + `UBSan` + `LeakSanitizer` clean.

---

## 🧩 Architecture & Data Model

```mermaid
flowchart LR
    CLI["main.c<br/>interactive menu"] --> WA["word_analyzer<br/>waIndexText / waIndexFile"]
    WA --> HT["hash_table<br/>htIncrement / htGet / htRemove"]
    HT --> B["HashTable.buckets[]<br/>calloc array"]
    B --> C["HashEntry chain<br/>key + cached djb2 hash + count"]
    CLI --> TOP["waPrintTopWords<br/>htCollectEntries + qsort"]
    TOP --> HT
```

`HashTable` (`hash_table.h`):

| Field | Type | Purpose |
|---|---|---|
| `buckets` | `HashEntry **` | Array of bucket heads, allocated with `calloc` |
| `capacity` | `size_t` | Current bucket count (`16` by default, doubled on rehash) |
| `count` | `size_t` | Number of unique keys |
| `collisions` | `size_t` | Cumulative new-key insertions into non-empty buckets (never reset by rehash) |

`HashEntry` (`hash_table.h`):

| Field | Type | Purpose |
|---|---|---|
| `key` | `char *` | Deep-copied heap string (`free` on removal) |
| `hash` | `uint64_t` | Cached `htHashDjb2(key)` for cheap rehashing |
| `count` | `size_t` | Frequency of the word (`>= 1`) |
| `next` | `HashEntry *` | Next node in the bucket chain |

### Contracts

* **`htHashDjb2`** — unsigned djb2 (`hash = 5381`, `hash * 33 + c`); `NULL` returns `0`.
* **`htInit` / `htFree`** — `initialCapacity == 0` falls back to `HT_INITIAL_CAPACITY`; `htFree` releases every node and zeroes the structure, safe to call twice.
* **`htIncrement`** — updates an existing key's counter or creates a node; when `(count + 1) / capacity >= 0.75`, `htResize` calls `calloc(newCapacity, ...)` and relinks existing nodes by cached `hash % newCapacity` without allocating new entries.
* **`htGet` / `htContains` / `htRemove`** — return `0 / -1` (`htContains` uses `1 / 0 / -1`); failed `htGet` leaves `*outCount` unchanged; `htRemove` rewires the chain from head, middle, or tail.
* **`waIndexText` / `waIndexFile`** — extract `isalnum` runs, fold to lower case, truncate each word to `WA_MAX_WORD_LEN - 1` (`63`) characters; file indexing reads char-by-char with `fgetc` and flushes the last word at EOF.
* **`waPrintTopWords`** — collects entry pointers, `qsort`s by `count DESC` then `strcmp(key) ASC`, prints up to `min(topN, size)` entries, and frees the temporary pointer array.

---

## 🗃️ Files

* **`hash_table.h` / `hash_table.c`** — core hash table: buckets, chains, rehashing, lookup, removal, statistics.
* **`word_analyzer.h` / `word_analyzer.c`** — tokenizer, file indexing, lower-case normalization, top-N printing.
* **`utils.h` / `utils.c`** — safe line-oriented `getInt` / `getString` input helpers (`MAX_BUFFER_SIZE = 256`).
* **`main.c`** — interactive CLI menu (`0` exit, `1` index text, `2` index file, `3` lookup, `4` remove, `5` top words, `6` stats, `7` clear). Keyboard lookup/removal inputs are lower-cased before hitting the table.
* **`tests/test_main.c`** — 189 colored checks across four named layers; also captures `stdout` through a POSIX pipe to verify top-N ordering and alphabetical tie-breaks.
* **`Makefile`** — targets `all`, `run`, `test`, `strict`, `clean`; strict build adds `-Wconversion`, `-Wshadow`, `-fanalyzer`, and the full warning stack.

---

## ⚙️ Build & Run

```bash
make        # build CLI and tests with ASan + UBSan
make run    # build and launch the interactive CLI
make test   # run all 189 checks (compact output)
make strict # clean + rebuild with -O2 and -fanalyzer
make clean  # remove binary, objects and .d files
```

Base compiler flags:

```
gcc -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined
```

The `Makefile` additionally enables `-Wconversion -Wshadow -Wjump-misses-init -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wvla -Wformat=2 -Wwrite-strings -Wcast-qual`.

Test suite: `table 52/52`, `collisions 31/31`, `rehash 25/25`, `analyzer 81/81` — `189 checks passed, 0 failed`.

---

## 🖥️ CLI

| Item | Action |
|---|---|
| `1` | Index a line typed on the keyboard |
| `2` | Index a text file by path |
| `3` | Look up a word (case-insensitive input) |
| `4` | Remove a word (case-insensitive input) |
| `5` | Print top `5` words by frequency |
| `6` | Print `capacity`, `count`, `load factor`, `collisions` |
| `7` | Clear the dictionary and reinitialize it |
| `0` | Free the table and exit (EOF also exits) |

Example session:

```
--- Hash table dictionary ---
1. Index a line of text
2. Index a text file
3. Look up a word
4. Remove a word
5. Show top words
6. Show table statistics
7. Clear the dictionary
0. Exit
choice: 1
text: Hello, hello! C11?
indexed, unique words: 2

--- Hash table dictionary ---
...
choice: 3
word: HELLO
'hello' appears 2 time(s)

choice: 5
LIST OF TOP 2 WORDS:
  1. WORD -> hello;
     COUNT -> 2
  2. WORD -> c11;
     COUNT -> 1

choice: 6
capacity:       16
unique:         2
load:           0.1250
collisions:     0
```

Errors go to `stderr`, e.g. `error: couldn't index 'missing.txt'` for a bad path.

---

## 🧪 Verified Edge Cases

* Empty string, empty table, missing keys, and `NULL` guards across all public functions.
* Repeated word increments the existing node's `count` without growing `count` or `collisions`; duplicate collisions are not double-counted.
* Forced collisions on tiny capacities plus removal from head, middle, tail, and missing-key `-1`.
* Rehash stress with `1000` unique keys from an initial capacity of `4`: all cached hashes still point to `hash % capacity`, frequencies survive, and `loadFactor < 0.75`.
* Word truncation to `63` characters in both text and file paths, including words spanning buffer boundaries and words ending exactly at EOF; `ferror` and `fclose` failures propagate as `-1`.
* Top-N output checks exact `stdout` ordering (`count DESC`, alphabetical tie-break) and `topN == 0` printing nothing.
* CLI smoke run covers indexing, case-insensitive lookup/removal, stats, clearing, invalid menu input, and clean exit.

---

## ⏱️ Complexity

| Operation | Average | Worst case | Notes |
|---|---|---|---|
| `htIncrement` | `O(1)` amortized | `O(n)` | Chain scan; occasional `O(n)` rehash amortized |
| `htGet` / `htContains` | `O(1)` | `O(n)` | Cached hash recomputation avoided on repeated calls |
| `htRemove` | `O(1)` | `O(n)` | Singly linked chain rewiring |
| `waIndexText` / `waIndexFile` | `O(N)` | `O(N)` | `N` input characters |
| `waPrintTopWords` | `O(U log U)` | `O(U log U)` | `U` unique words, `O(U)` temporary array |

---

## 👤 Author

* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Part of:** [C Journey](../README.md)
