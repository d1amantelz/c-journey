#include "utils.h"
#include "history.h"
#include <stdio.h>

int main(void)
{
    History history;
    historyInit(&history);

    int flag = 1;
    int choice = -1;
    char buffer[MAX_BUFFER_SIZE];

    while (flag)
    {
        printf("\n1. New Action, 2. Undo, 3. Redo, 4. Show history, 0. Exit");
        printf("\n>> ");
        choice = getInt();

        switch (choice)
        {
        case 1:
            printf("\nEnter action name: ");
            getString(buffer, MAX_BUFFER_SIZE);
            historyPush(&history, buffer);
            break;
        case 2:
            historyUndo(&history);
            break;
        case 3:
            historyRedo(&history);
            break;
        case 4:
            historyPrint(&history);
            break;
        case 0:
            printf("\nExiting!\n");
            flag = 0;
            break;
        default:
            printf("\nIncorrect input! Try again!\n");
            break;
        }
    }

    historyFree(&history);

    return 0;
}
