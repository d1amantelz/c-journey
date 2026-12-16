#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "hash_table.h"
#include "utils.h"
#include "word_analyzer.h"

/* Сколько слов по умолчанию показывает пункт меню "Top words". */
#define MENU_TOP_WORDS 5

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

/* TODO (Слой 4): клавиатурный ввод сейчас уходит в словарь как есть; привести к нижнему регистру. */

int main(void)
{
    HashTable table = {0};
    bool running = true;

    if (htInit(&table, 0) != 0)
    {
        fprintf(stderr, "error: hash table initialization failed\n");
        return EXIT_FAILURE;
    }

    while (running)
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

                if (waIndexText(&table, text) != 0)
                {
                    fprintf(stderr, "error: text indexing failed\n");
                }
                else
                {
                    printf("indexed, unique words: %zu\n", table.count);
                }

                break;
            }

            case 2:
            {
                char filepath[MAX_BUFFER_SIZE];

                printf("path: ");
                getString(filepath, MAX_BUFFER_SIZE);

                if (waIndexFile(&table, filepath) != 0)
                {
                    fprintf(stderr, "error: couldn't index '%s'\n", filepath);
                }
                else
                {
                    printf("indexed, unique words: %zu\n", table.count);
                }

                break;
            }

            case 3:
            {
                char word[MAX_BUFFER_SIZE];
                size_t count = 0;

                printf("word: ");
                getString(word, MAX_BUFFER_SIZE);

                if (htGet(&table, word, &count) != 0)
                {
                    printf("'%s' is not in the dictionary\n", word);
                }
                else
                {
                    printf("'%s' appears %zu time(s)\n", word, count);
                }

                break;
            }

            case 4:
            {
                char word[MAX_BUFFER_SIZE];

                printf("word: ");
                getString(word, MAX_BUFFER_SIZE);

                if (htRemove(&table, word) != 0)
                {
                    printf("'%s' is not in the dictionary\n", word);
                }
                else
                {
                    printf("'%s' removed\n", word);
                }

                break;
            }

            case 5:
            {
                if (waPrintTopWords(&table, MENU_TOP_WORDS) != 0)
                {
                    fprintf(stderr, "error: couldn't print top words\n");
                }

                break;
            }

            case 6:
            {
                printf("capacity:   %zu\n", table.capacity);
                printf("unique:     %zu\n", table.count);
                printf("load:       %.4f\n", htLoadFactor(&table));
                printf("collisions: %zu\n", table.collisions);

                break;
            }

            case 7:
            {
                htFree(&table);

                if (htInit(&table, 0) != 0)
                {
                    fprintf(stderr, "error: hash table re-initialization failed\n");
                    return EXIT_FAILURE;
                }

                printf("dictionary cleared\n");

                break;
            }

            case 0:
            {
                running = false;
                break;
            }

            default:
            {
                printf("invalid choice\n");
                break;
            }
        }
    }

    htFree(&table);
    printf("bye\n");

    return EXIT_SUCCESS;
}
