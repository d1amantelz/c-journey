# 🧮 Project 10: Expression Calculator (Infix → RPN → Result)

> Three-stage expression pipeline in pure **C (`C11`)**: an FSM **lexer** (`expectOperand` + parenthesis balance) turns the raw string into a dynamic `TokenList`, Dijkstra's **shunting-yard** (`TokenStack` of operators, precedence `+ -` = `1`, `* /` = `2`, left associativity) rewrites it into **RPN**, and the **RPN evaluator** (`TokenStack` of numbers) folds it into a `double`. Every operation speaks one `CalcStatus` contract, and all temporary lists/stacks are freed on every return path — `AddressSanitizer`, `UndefinedBehaviorSanitizer` and `LeakSanitizer` clean across 144 checks.

---

## 🧩 Architecture & Data Model

```mermaid
flowchart LR
    S["source string"] --> L["lexer<br/>expectOperand FSM<br/>paren balance"]
    L --> I["TokenList (infix)"]
    I --> R["infixToRpn<br/>shunting-yard<br/>TokenStack of operators"]
    R --> P["TokenList (RPN)"]
    P --> E["evalRpn<br/>TokenStack of numbers"]
    E --> D["double result"]
```

The three stages never share a stack: `infixToRpn` owns the operator stack and `evalRpn` owns the number stack, so a broken stage can be spotted by its own status code before the next one runs. `evalExpression` is the one-call wrapper (`lexExpression -> infixToRpn -> evalRpn`) with a single `cleanup` label freeing both temporary lists.

Every token carries the same payload, `Token` (`16` bytes, no internal padding):

| Field | Type | Purpose |
|---|---|---|
| `number` | `double` | Operand value (`TOK_NUMBER` only; `0.0` otherwise) |
| `type` | `TokenType` | `TOK_NUMBER`, `TOK_OP`, `TOK_LPAREN`, `TOK_RPAREN` |
| `op` | `OpType` | Operation code (`TOK_OP` only; `OP_ADD` otherwise) |

`TokenList` (`data`, `size`, `capacity`) and `TokenStack` (same layout, top at `data[size - 1]`) both grow geometrically `×2` through a safe `realloc(temp)` pattern with `size_t` overflow guards.

### `CalcStatus` contract

| Code | Name | Meaning | Produced by |
|---:|---|---|---|
| `0` | `CALC_OK` | Success | all modules |
| `-1` | `CALC_ERR_NULL` | `NULL` argument or zero capacity | all modules |
| `-2` | `CALC_ERR_ALLOC` | `malloc`/`realloc` refusal or `size_t` overflow | `token`, `stack`, `lexer`, `rpn` |
| `-3` | `CALC_ERR_SYNTAX` | Alphabet/grammar violation, unbalanced operands, unknown operator | `lexer`, `rpn` |
| `-4` | `CALC_ERR_PAREN` | Mismatched parentheses | `lexer`, `rpn` |
| `-5` | `CALC_ERR_DIV_ZERO` | Division by `0.0` (`rhs == 0.0` checked before the division) | `rpn` |
| `-6` | `CALC_ERR_EMPTY` | Empty expression / empty input list | `lexer`, `rpn` |

---

## 🗃️ Files

* **`token.h` / `token.c`** — shared model and dynamic token list:
  * `tokenListInit` — allocates `data[initialCapacity]`, rejects `0`, `NULL` and `initialCapacity * sizeof(Token)` overflow; the struct is zeroed first so `tokenListFree` is safe after a refusal.
  * `tokenListPush` — copies the token into a local buffer before `realloc`, grows `×2` when full.
  * `tokenListPrint` — single-line dump (`10 2 3 + -`) with a trailing `'\n'`.
  * `tokenListFree` — idempotent teardown (`data = NULL`, `size = capacity = 0`).
* **`stack.h` / `stack.c`** — the same `realloc ×2` discipline for a LIFO container:
  * `stackInit`, `stackPush`, `stackPop`, `stackPeek`, `stackIsEmpty`, `stackFree`.
  * `stackPop` / `stackPeek` report `CALC_ERR_EMPTY` on an empty stack; callers translate that code into their own contract before returning.
* **`lexer.h` / `lexer.c`** — raw string to `TokenList`:
  * Skips `isspace((unsigned char)c)`, parses numbers only when the current char is a digit or `.` (so `strtod` can never swallow a binary `-`), and validates `end != p`, `errno != ERANGE` and `isfinite`.
  * FSM `expectOperand`: at `1` only a number or `(` is accepted; at `0` only an operator or `)` is accepted. `()`, leading/double operators (`+ 2`, `3 + * 2`), `3 4` and `3 (4)` are `CALC_ERR_SYNTAX`; stray `)` and a non-zero final balance are `CALC_ERR_PAREN`.
* **`rpn.h` / `rpn.c`** — shunting-yard and evaluator:
  * `infixToRpn` — `O(N)` pass with the operator stack: pops every `TOK_OP` with `opPrecedence(top.op) >= opPrecedence(cur.op)` (equal precedence included, otherwise `8 / 2 * 3` would become `8 / (2 * 3)`), keeps `(` as a barrier and never lets a bracket reach the output. Re-validates the grammar of the incoming list (`-3`) and the parenthesis balance (`-4`), so a hand-built list cannot slip through.
  * `evalRpn` — first `pop` is the **right** operand `rhs`, the second is **left** `lhs`; computes `lhs op rhs`, rejects `rhs == 0.0` with `-5`, and requires exactly one number left on the stack (`-3` otherwise).
  * `evalExpression` — `lexExpression -> infixToRpn -> evalRpn` with one `cleanup` label; returns the first error code.
* **`main.c`** — interactive menu CLI (`1` evaluate, `0` exit) with safe `scanf`/`fgets` helpers that drain the rest of the line.
* **`tests/test_main.c`** — 144 colored `assert`-style checks in four blocks (`token`, `lexer`, `rpn`, `eval`), each runnable alone by name.

---

## ⚙️ Build & Run

```bash
make        # strict flags + AddressSanitizer + UndefinedBehaviorSanitizer
make run    # build and launch the CLI
make test   # build and run the 144-check suite
make clean  # remove binary, objects and dependency files
```

Compiled with strict flags and sanitizers:
```
gcc -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined
```

Test suite: `token 28/28`, `lexer 45/45`, `rpn 38/38`, `eval 33/33` — `144 checks passed, 0 failed`.

---

## 🖥️ CLI

| Item | Action |
|---|---|
| `1` | Read one expression with `fgets` (512-byte buffer) and evaluate it |
| `0` | Exit |

Example session:

```
=== Expression Calculator ===

1. Evaluate expression, 0. Exit
>> 1

Enter expression (e.g. 12 * 3 - 5 + 10):
>> (12 - 4) / (1 + 1) * 3

Result: 12
```

Errors are reported through the same `CalcStatus` contract, e.g. `1/0` -> `Error: division by zero`, an empty line -> `Error: empty expression`.

---

## 🧪 Verified Edge Cases
* Alphabet and FSM: unary `-5`, `3 + * 2`, `3 4`, `3 (4)`, `()`, `1 +`, `(1 + 2` and `1 + 2)` are all rejected with the correct code (`-3` / `-4`).
* Number span is re-validated after `strtod` (digits plus at most one dot), so `0x10`, `1e5` and `1.2.3` are `CALC_ERR_SYNTAX` while `.5 + .5` and `1. + 2` still parse.
* `NULL` and empty-input guards for `tokenList*`, `stack*`, `lexExpression`, `infixToRpn`, `evalRpn` and `evalExpression`.
* Zero operands survive: `0 + 1`, `0 * 5`, `0`, `((1+2)*(3-4))`, `2 / (1 - 1)` -> `-5`, `1.5 * 2`.
* Re-entrancy: a second `infixToRpn` call resets `outRpn->size` and produces the same output; every failure path frees its local stack.
* Left associativity: `8 / 2 * 3 = 12`, `2 - 3 = -1`; mixed priority `3 + 4 * 2 / (1 - 5) = 1`.
* Whole suite and the CLI run clean under `ASan` + `UBSan` + `LeakSanitizer`.

---

## ⏱️ Complexity

| Stage | Structure | Time | Memory |
|---|---|---|---|
| `lexExpression` | `TokenList` (`realloc ×2`) | `O(N)` | `O(N)` |
| `infixToRpn` | `TokenStack` | `O(N)` (each token pushed/popped once) | `O(N)` |
| `evalRpn` | `TokenStack` | `O(N)` | `O(N)` |
| `tokenListPush` / `stackPush` | dynamic array | `O(1)` amortized | — |

---

## 👤 Author
* **GitHub:** [@d1amantelz](https://github.com/d1amantelz)
* **Part of:** [C Journey](../README.md)
