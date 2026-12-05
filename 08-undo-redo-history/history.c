#include "history.h"
#include <stdio.h>
#include <stdlib.h>

static HistoryNode *createNode(const char *action)
{
    HistoryNode *newNode = malloc(sizeof(HistoryNode));

    if (newNode == NULL)
    {
        printf("\nFailed to allocate memory for the new action. Exiting!\n");
        return NULL;
    }

    snprintf(newNode->action, sizeof(newNode->action), "%s", action);
    newNode->prev = NULL;
    newNode->next = NULL;
    return newNode;
}

void historyInit(History *history)
{
    history->head = NULL;
    history->tail = NULL;
    history->current = NULL;
    history->size = 0;
}

int historyPush(History *history, const char *action)
{
    HistoryNode *newNode = createNode(action);

    if (newNode == NULL)
    {
        return -1;
    }

    if (history->size == 0)
    {
        history->head = newNode;
        history->tail = newNode;
        history->current = newNode;
        history->size++;
        return 0;
    }

    if (history->current != history->tail)
    {
        HistoryNode *current = history->current->next;

        while (current != NULL)
        {
            HistoryNode *temp = current->next;
            free(current);
            history->size--;
            current = temp;
        }
    }

    newNode->prev = history->current;
    history->current->next = newNode;
    newNode->next = NULL;

    history->tail = newNode;
    history->current = newNode;
    history->size++;

    return 0;
}

void historyPrint(const History *history)
{
    printf("\n");

    if (history->head == NULL)
    {
        printf("\nHistory is empty. Add some actions first!\n");
        return;
    }

    HistoryNode *current = history->head;
    int count = 0;

    printf("Action history:\n");

    while (current != NULL)
    {
        printf("%d. %s", ++count, current->action);
        if (current == history->current)
        {
            printf(" [CURRENT]");
        }
        printf("\n");
        current = current->next;
    }
}

void historyFree(History *history)
{
    HistoryNode *current = history->head;

    while (current != NULL)
    {
        HistoryNode *temp = current->next;
        free(current);
        current = temp;
    }

    history->head = NULL;
    history->tail = NULL;
    history->current = NULL;
    history->size = 0;
}

void historyUndo(History *history)
{
    if (history->head == history->current)
    {
        printf("\nNothing to undo: already at the oldest action!\n");
        return;
    }
    history->current = history->current->prev;
    printf("\nThe action has been undone!\n");
}

void historyRedo(History *history)
{
    if (history->current == history->tail)
    {
        printf("\nNothing to redo: already at the latest action!\n");
        return;
    }
    history->current = history->current->next;
    printf("\nThe action has been redone!\n");
}