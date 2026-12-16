#include "utils.h"

#include <stdio.h>
#include <string.h>

/* Инфраструктурный слой ввода: не содержит логики словаря и анализатора. */

int getInt(void)
{
    int value = 0;
    int fields = scanf("%d", &value);
    int c;

    while ((c = getchar()) != '\n' && c != EOF)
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

void getString(char *str, int maxSize)
{
    int c;

    if (str == NULL || maxSize <= 1)
    {
        return;
    }

    if (fgets(str, maxSize, stdin) == NULL)
    {
        str[0] = '\0';
        return;
    }

    if (strchr(str, '\n') == NULL)
    {
        while ((c = getchar()) != '\n' && c != EOF)
        {
        }
    }

    str[strcspn(str, "\n")] = '\0';
}
