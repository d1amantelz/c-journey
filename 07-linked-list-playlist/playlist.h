#ifndef PLAYLIST_H
#define PLAYLIST_H

#include <stddef.h>

typedef struct Track
{
    char title[64];
    char artist[64];
    int duration_sec;
    struct Track *next;
} Track;

typedef struct
{
    Track *head;
    size_t size;
} Playlist;

void playlistInit(Playlist *pl);

int playlistPushFront(Playlist *pl, const char *title, const char *artist, int duration);

void playlistPrint(const Playlist *pl);

void playlistFree(Playlist *pl);

int playlistPushBack(Playlist *pl, const char *title, const char *artist, int duration);

Track *playlistFind(const Playlist *pl, const char *title);

int playlistRemoveAt(Playlist *pl, size_t index);

int playlistRemoveByTitle(Playlist *pl, const char *title);

int playlistReverse(Playlist *pl);

#endif