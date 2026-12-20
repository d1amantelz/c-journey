#include <stdlib.h>
#include <string.h>
#include "bst.h"

static BstNode *createNode(const char *key)
{
    BstNode *node;

    node = malloc(sizeof *node);

    if (node == NULL)
    {
        return NULL;
    }

    node->key = malloc((strlen(key) + 1) * sizeof *node->key);

    if (node->key == NULL)
    {
        free(node);
        return NULL;
    }

    strcpy(node->key, key);
    node->left = NULL;
    node->right = NULL;
    return node;
}

void bstInit(BstTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    tree->root = NULL;
    tree->count = 0;
}

int bstInsert(BstTree *tree, const char *key)
{
    if (tree == NULL || key == NULL || key[0] == '\0')
    {
        return -1;
    }

    BstNode *node;
    BstNode **curr = &tree->root;

    while (*curr != NULL)
    {
        int cmp = strcmp(key, (*curr)->key);
        if (cmp == 0)
        {
            return 1;
        }
        curr = (cmp < 0) ? &((*curr)->left) : &((*curr)->right);
    }

    node = createNode(key);

    if (node == NULL)
    {
        return -1;
    }

    *curr = node;
    tree->count++;
    return 0;
}

bool bstContains(const BstTree *tree, const char *key)
{
    if (tree == NULL || key == NULL || key[0] == '\0')
    {
        return false;
    }

    BstNode *curr = tree->root;

    while (curr != NULL)
    {
        int cmp = strcmp(key, curr->key);
        if (cmp == 0)
        {
            return true;
        }
        curr = (cmp < 0) ? curr->left : curr->right;
    }

    return false;
}

int bstRemove(BstTree *tree, const char *key)
{
    if (tree == NULL || key == NULL || key[0] == '\0')
    {
        return -1;
    }

    BstNode **curr = &tree->root;

    while (*curr != NULL)
    {
        int cmp = strcmp(key, (*curr)->key);
        if (cmp == 0)
        {
            BstNode *target = *curr;

            if (target->left == NULL)
            {
                *curr = target->right;
                free(target->key);
            }
            else if (target->right == NULL)
            {
                *curr = target->left;
                free(target->key);
            }
            else
            {
                BstNode **succ = &target->right;

                while ((*succ)->left != NULL)
                {
                    succ = &(*succ)->left;
                }

                BstNode *succNode = *succ;
                free(target->key);
                target->key = succNode->key;
                *succ = succNode->right;
                free(succNode);
            }

            free(target);
            tree->count--;
            return 0;
        }
        curr = (cmp < 0) ? &(*curr)->left : &(*curr)->right;
    }

    return 1;
}

size_t bstSuggestPrefix(const BstTree *tree, const char *prefix, const char **outKeys, size_t maxOut)
{
    (void)tree;
    (void)prefix;
    (void)outKeys;
    (void)maxOut;

    return 0;
}

void bstPrintInOrder(const BstTree *tree)
{
    (void)tree;
}

void bstDestroy(BstTree *tree)
{
    (void)tree;
}
