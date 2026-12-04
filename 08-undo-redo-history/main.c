#include "history.h"
#include <stdio.h>

int main(void)
{

    History history;
    historyInit(&history);

    historyPush(&history, "Action A");
    historyPush(&history, "Action B");
    historyPush(&history, "Action C");
    historyPrint(&history);

    historyUndo(&history);
    historyUndo(&history);
    historyUndo(&history);
    historyPrint(&history);
    historyPush(&history, "Action D");
    historyPrint(&history);

    historyFree(&history);

    return 0;
}
