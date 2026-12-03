#include "playlist.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Track *createTrack(const char *title, const char *artist, int duration)
{
    Track *newNode = malloc(sizeof(Track));

    if (newNode == NULL)
    {
        printf("\nНе удалось выделить память. Выход!\n");
        return NULL;
    }

    snprintf(newNode->title, sizeof(newNode->title), "%s", title);
    snprintf(newNode->artist, sizeof(newNode->artist), "%s", artist);
    newNode->duration_sec = duration;
    newNode->next = NULL;

    return newNode;
}

void playlistInit(Playlist *pl)
{
    pl->head = NULL;
    pl->size = 0;
}

int playlistPushFront(Playlist *pl, const char *title, const char *artist, int duration)
{
    Track *newNode = createTrack(title, artist, duration);

    if (newNode == NULL)
    {
        return -1;
    }

    newNode->next = pl->head;
    pl->head = newNode;
    pl->size++;

    return 0;
}

void playlistPrint(const Playlist *pl)
{
    if (pl->head == NULL)
    {
        printf("\nСписок пуст, добавьте элементы!\n");
        return;
    }

    Track *curr = pl->head;
    int count = -1;

    while (curr != NULL)
    {
        printf("%d. \"%s\" (%s) | %d seconds\n", ++count, curr->title, curr->artist, curr->duration_sec);
        curr = curr->next;
    }
}

void playlistFree(Playlist *pl)
{
    Track *curr = pl->head;

    while (curr != NULL)
    {
        Track *temp = curr->next;
        free(curr);
        curr = temp;
    }

    pl->head = NULL;
    pl->size = 0;
}

int playlistPushBack(Playlist *pl, const char *title, const char *artist, int duration)
{
    Track *newNode = createTrack(title, artist, duration);

    if (newNode == NULL)
    {
        return -1;
    }

    if (pl->head == NULL)
    {
        pl->head = newNode;
        pl->size++;
        return 0;
    }

    Track *curr = pl->head;

    while (curr->next != NULL)
    {
        curr = curr->next;
    }

    curr->next = newNode;
    pl->size++;
    return 0;
}

Track *playlistFind(const Playlist *pl, const char *title)
{
    Track *curr = pl->head;

    while (curr != NULL)
    {
        if (strcmp(curr->title, title) == 0)
        {
            return curr;
        }
        curr = curr->next;
    }

    return curr;
}

int playlistRemoveAt(Playlist *pl, size_t index)
{
    if (pl->head == NULL || index >= pl->size)
    {
        printf("\nНевозможно удалить элемент!\n");
        return -1;
    }

    if (index == 0)
    {
        Track *toDelete = pl->head;
        pl->head = toDelete->next;
        free(toDelete);
        pl->size--;
    }
    else
    {
        Track *curr = pl->head;
        size_t pos = 0;

        while (pos < index - 1)
        {
            curr = curr->next;
            pos++;
        }

        Track *toDelete = curr->next;
        curr->next = toDelete->next;
        free(toDelete);
        pl->size--;
    }

    return 0;
}

int playlistRemoveByTitle(Playlist *pl, const char *title)
{
    if (pl->head == NULL)
    {
        printf("\nНевозможно удалить из пустого списка!\n");
        return -1;
    }

    if (strcmp(pl->head->title, title) == 0)
    {
        Track *toDelete = pl->head;
        pl->head = toDelete->next;
        free(toDelete);
        pl->size--;
        return 0;
    }

    Track *curr = pl->head;

    while (curr->next != NULL)
    {
        if (strcmp(curr->next->title, title) == 0)
        {
            Track *toDelete = curr->next;
            curr->next = toDelete->next;
            free(toDelete);
            pl->size--;
            return 0;
        }

        curr = curr->next;
    }

    printf("\nНет трека с таким названием для удаления!\n");
    return -1;
}

int playlistReverse(Playlist *pl)
{
    if (pl == NULL || pl->head == NULL)
    {
        printf("\nНевозможно развернуть плейлист!\n");
        return -1;
    }

    if (pl->head->next == NULL) {
        printf("\nНевозможно развернуть плейлист с 1 треком!\n");
        return 0;
    }

    Track *prev = NULL;
    Track *curr = pl->head;
    Track *next = NULL;

    while (curr != NULL) {
        next = curr->next;
        curr->next = prev;
        prev = curr;
        curr = next;
    }

    pl->head = prev;
    return 0;
}