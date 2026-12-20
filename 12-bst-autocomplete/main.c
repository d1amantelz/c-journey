#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bst.h"

#define MAX_BUFFER_SIZE 256
#define MAX_SUGGESTIONS 16

static int getInt(void)
{
    int value = 0;
    int fields = scanf("%d", &value);
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }

    if (fields == EOF)
    {
        return 0;
    }

    if (fields != 1)
    {
        return -1;
    }

    return value;
}

static void getString(char *str, size_t maxSize)
{
    int ch;

    if (str == NULL || maxSize <= 1)
    {
        return;
    }

    if (fgets(str, (int)maxSize, stdin) == NULL)
    {
        str[0] = '\0';
        return;
    }

    if (strchr(str, '\n') == NULL)
    {
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }
    }

    str[strcspn(str, "\n")] = '\0';
}

static void printMenu(void)
{
    printf("\n--- BST autocomplete ---\n");
    printf("1. Add a word\n");
    printf("2. Find an exact word\n");
    printf("3. Suggest by prefix\n");
    printf("4. Remove a word\n");
    printf("5. Show all words\n");
    printf("6. Clear the tree\n");
    printf("0. Exit\n");
    printf("choice: ");
}

int main(void)
{
    BstTree tree = {0};

    bstInit(&tree);

    while (1)
    {
        printMenu();
        int choice = getInt();

        switch (choice)
        {
        case 1:
        {
            char word[MAX_BUFFER_SIZE];
            int status;

            printf("word: ");
            getString(word, sizeof word);

            status = bstInsert(&tree, word);

            if (status == 0)
            {
                printf("\n'%s' added (words: %zu)\n", word, tree.count);
            }
            else if (status == 1)
            {
                printf("\n'%s' is already in the tree\n", word);
            }
            else
            {
                printf("\nerror: couldn't add '%s'\n", word);
            }

            break;
        }
        case 2:
        {
            char word[MAX_BUFFER_SIZE];

            printf("word: ");
            getString(word, sizeof word);

            if (bstContains(&tree, word))
            {
                printf("\n'%s' found\n", word);
            }
            else
            {
                printf("\n'%s' is not in the tree\n", word);
            }

            break;
        }
        case 3:
        {
            char prefix[MAX_BUFFER_SIZE];
            const char *matches[MAX_SUGGESTIONS];
            size_t matchCount;

            printf("prefix: ");
            getString(prefix, sizeof prefix);

            matchCount = bstSuggestPrefix(&tree, prefix, matches, MAX_SUGGESTIONS);

            if (matchCount == 0)
            {
                printf("\nno suggestions for '%s'\n", prefix);
            }
            else
            {
                printf("\nsuggestions (%zu):\n", matchCount);

                for (size_t i = 0; i < matchCount; i++)
                {
                    printf("  %s\n", matches[i]);
                }
            }

            break;
        }
        case 4:
        {
            char word[MAX_BUFFER_SIZE];
            int status;

            printf("word: ");
            getString(word, sizeof word);

            status = bstRemove(&tree, word);

            if (status == 0)
            {
                printf("\n'%s' removed (words: %zu)\n", word, tree.count);
            }
            else if (status == 1)
            {
                printf("\n'%s' is not in the tree\n", word);
            }
            else
            {
                printf("\nerror: couldn't remove '%s'\n", word);
            }

            break;
        }
        case 5:
        {
            printf("\nwords:\n");
            bstPrintInOrder(&tree);
            break;
        }
        case 6:
        {
            bstDestroy(&tree);
            bstInit(&tree);
            printf("\ntree cleared\n");
            break;
        }
        case 0:
        {
            bstDestroy(&tree);
            printf("\nbye\n");
            return EXIT_SUCCESS;
        }
        default:
        {
            printf("\ninvalid choice\n");
            break;
        }
        }
    }
}
