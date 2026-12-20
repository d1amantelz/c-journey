#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

/* Узел дерева поиска: глубоко скопированный ключ и два потомка. */
typedef struct BstNode
{
    char *key;
    struct BstNode *left;
    struct BstNode *right;
} BstNode;

/* Бинарное дерево поиска с корнем и счётчиком узлов. */
typedef struct
{
    BstNode *root;
    size_t count;
} BstTree;

/* Инициализирует пустое дерево (root = NULL, count = 0); NULL — no-op. */
void bstInit(BstTree *tree);

/* Вставляет копию строки key; дубликат игнорируется.
   0 — вставлено, 1 — уже есть, -1 — ошибка (NULL, пустой ключ, malloc). */
int bstInsert(BstTree *tree, const char *key);

/* Точный поиск слова; NULL/пустой ключ/отсутствие — false. */
bool bstContains(const BstTree *tree, const char *key);

/* Удаляет узел (0, 1 или 2 потомка через in-order successor), освобождает key и узел.
   0 — удалено, 1 — ключ не найден, -1 — ошибка (NULL, пустой ключ). */
int bstRemove(BstTree *tree, const char *key);

/* Заполняет outKeys указателями на слова с префиксом prefix в лексикографическом
   порядке (in-order с отсечением ветвей). Не более maxOut записей.
   Возвращает число записанных; 0 при NULL или maxOut == 0; пустой prefix -> все слова. */
size_t bstSuggestPrefix(const BstTree *tree, const char *prefix, const char **outKeys, size_t maxOut);

/* Печатает все слова в алфавитном порядке (in-order). */
void bstPrintInOrder(const BstTree *tree);

/* Полное освобождение всех узлов и строк (post-order), обнуление дерева;
   NULL — no-op, идемпотентна. */
void bstDestroy(BstTree *tree);

#endif
