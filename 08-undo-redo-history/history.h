#ifndef HISTORY_H
#define HISTORY_H
#define MAX_BUFFER_SIZE 64

#include <stddef.h>

typedef struct HistoryNode
{
    char action[MAX_BUFFER_SIZE];
    struct HistoryNode *prev;
    struct HistoryNode *next;
} HistoryNode;

typedef struct
{
    HistoryNode *head;
    HistoryNode *tail;
    HistoryNode *current;
    size_t size;
} History;

void historyInit(History *history);

int historyPush(History *history, const char *action);

void historyUndo(History *history);

void historyRedo(History *history);

void historyPrint(const History *history);

void historyFree(History *history);

#endif