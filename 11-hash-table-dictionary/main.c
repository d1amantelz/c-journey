#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "hash_table.h"
#include "word_analyzer.h"
#include "utils.h"

#define MENU_TOP_WORDS 5

static void toLowercase(char string[])
{
    while (*string != '\0')
    {
        unsigned char ch = (unsigned char)*string;
        *string = (char)tolower(ch);
        string++;
    }
}

static void printMenu(void)
{
    printf("\n--- Hash table dictionary ---\n");
    printf("1. Index a line of text\n");
    printf("2. Index a text file\n");
    printf("3. Look up a word\n");
    printf("4. Remove a word\n");
    printf("5. Show top words\n");
    printf("6. Show table statistics\n");
    printf("7. Clear the dictionary\n");
    printf("0. Exit\n");
    printf("choice: ");
}

int main(void)
{

    HashTable ht = {0};

    if (htInit(&ht, 0) != 0)
    {
        fprintf(stderr, "error: hash table initialization failed!\n");
        return EXIT_FAILURE;
    }

    while (1)
    {
        printMenu();
        int choice = getInt();

        switch (choice)
        {
        case 1:
        {
            char text[MAX_BUFFER_SIZE];

            printf("text: ");
            getString(text, MAX_BUFFER_SIZE);

            if (waIndexText(&ht, text) != 0)
            {
                fprintf(stderr, "\nerror: text indexing failed\n");
            }
            else
            {
                printf("\nindexed, unique words: %zu\n", ht.count);
            }

            break;
        }
        case 2:
        {
            char filepath[MAX_BUFFER_SIZE];

            printf("path: ");
            getString(filepath, MAX_BUFFER_SIZE);

            if (waIndexFile(&ht, filepath) != 0)
            {
                fprintf(stderr, "\nerror: couldn't index '%s'\n", filepath);
            }
            else
            {
                printf("\nindexed, unique words: %zu\n", ht.count);
            }

            break;
        }
        case 3:
        {
            char word[MAX_BUFFER_SIZE];
            size_t count = 0;

            printf("word: ");
            getString(word, MAX_BUFFER_SIZE);
            toLowercase(word);

            if (htGet(&ht, word, &count) != 0)
            {
                printf("\n'%s' is not in the dictionary\n", word);
            }
            else
            {
                printf("\n'%s' appears %zu time(s)\n", word, count);
            }

            break;
        }
        case 4:
        {
            char word[MAX_BUFFER_SIZE];

            printf("word: ");
            getString(word, MAX_BUFFER_SIZE);
            toLowercase(word);

            if (htRemove(&ht, word) != 0)
            {
                printf("\n'%s' is not in the dictionary\n", word);
            }
            else
            {
                printf("\n'%s' removed\n", word);
            }

            break;
        }
        case 5:
        {
            if (waPrintTopWords(&ht, MENU_TOP_WORDS) != 0)
            {
                fprintf(stderr, "\nerror: couldn't print top words\n");
            }

            break;
        }
        case 6:
        {
            printf("\ncapacity:       %zu\n", ht.capacity);
            printf("unique:         %zu\n", ht.count);
            printf("load:           %.4f\n", htLoadFactor(&ht));
            printf("collisions:     %zu\n", ht.collisions);
            break;
        }
        case 7:
        {
            htFree(&ht);

            if (htInit(&ht, 0))
            {
                fprintf(stderr, "\nerror: hash table re-initialization failed\n");
                return EXIT_FAILURE;
            }
            else
            {
                printf("\ndictionary cleared\n");
            }

            break;
        }
        case 0:
        {
            htFree(&ht);
            printf("\nbye\n");
            return EXIT_SUCCESS;
        }
        default:
        {
            printf("\ninvalid choice\n");
        }
        }
    }
}
