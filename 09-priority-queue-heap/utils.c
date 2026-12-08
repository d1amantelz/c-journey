#include "utils.h"
#include <stdio.h>
#include <string.h>

int getInt(void)
{
    int value = 0;
    int status = scanf("%d", &value);
    int c;

    while ((c = getchar()) != '\n' && c != EOF)
    {
    }

    if (status == EOF)
    {
        return 0;
    }

    if (status != 1)
    {
        return -1;
    }

    return value;
}

void getString(char *str, int max_len)
{
    int c;

    if (fgets(str, max_len, stdin) == NULL)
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
