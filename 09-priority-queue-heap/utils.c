#include "utils.h"
#include <stdio.h>
#include <string.h>

int getInt(void)
{
    int value;
    int flag = 0;
    int res = scanf("%d", &value);
    if (res == EOF)
        return 0;

    if (res != 1)
        flag = -1;
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;

    if (flag < 0)
        return flag;
    return value;
}

void getString(char str[], int max_len)
{
    if (fgets(str, max_len, stdin) == NULL)
    {
        str[0] = '\0';
        return;
    }
    if (strchr(str, '\n') == NULL)
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    str[strcspn(str, "\n")] = '\0';
}
