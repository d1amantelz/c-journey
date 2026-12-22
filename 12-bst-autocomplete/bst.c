#include <stdio.h>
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

    const BstNode *curr = tree->root;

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
                free(target);
            }
            else if (target->right == NULL)
            {
                *curr = target->left;
                free(target->key);
                free(target);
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

            tree->count--;
            return 0;
        }
        curr = (cmp < 0) ? &(*curr)->left : &(*curr)->right;
    }

    return 1;
}

static void bstSuggestNode(const BstNode *node,
                           const char *prefix,
                           size_t prefixLen,
                           const char **outKeys,
                           size_t maxOut,
                           size_t *written)
{
    if (node == NULL || *written >= maxOut)
    {
        return;
    }

    int cmp = strncmp(node->key, prefix, prefixLen);

    if (cmp < 0)
    {
        bstSuggestNode(node->right, prefix, prefixLen, outKeys, maxOut, written);
    }
    else if (cmp > 0)
    {
        bstSuggestNode(node->left, prefix, prefixLen, outKeys, maxOut, written);
    }
    else
    {
        bstSuggestNode(node->left, prefix, prefixLen, outKeys, maxOut, written);

        if (*written < maxOut)
        {
            outKeys[*written] = node->key;
            (*written)++;
        }

        bstSuggestNode(node->right, prefix, prefixLen, outKeys, maxOut, written);
    }
}

size_t bstSuggestPrefix(const BstTree *tree, const char *prefix, const char **outKeys, size_t maxOut)
{
    if (tree == NULL ||
        tree->root == NULL ||
        prefix == NULL ||
        outKeys == NULL ||
        maxOut == 0)
    {
        return 0;
    }

    size_t written = 0;
    bstSuggestNode(tree->root, prefix, strlen(prefix), outKeys, maxOut, &written);
    return written;
}

static void bstPrintNode(const BstNode *node)
{
    if (node == NULL)
    {
        return;
    }

    bstPrintNode(node->left);
    printf("%s\n", node->key);
    bstPrintNode(node->right);
}

void bstPrintInOrder(const BstTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    bstPrintNode(tree->root);
}

static void destroyNode(BstNode *node)
{
    if (node == NULL)
    {
        return;
    }

    destroyNode(node->left);
    destroyNode(node->right);
    free(node->key);
    free(node);
}

void bstDestroy(BstTree *tree)
{
    if (tree == NULL)
    {
        return;
    }

    destroyNode(tree->root);
    tree->root = NULL;
    tree->count = 0;
}
