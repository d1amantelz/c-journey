#include "playlist.h"
#include <stdio.h>

int main(void)
{
    Playlist playlist;

    printf("=== 1. Инициализация пустого плейлиста ===\n");
    playlistInit(&playlist);
    playlistPrint(&playlist);

    printf("\n=== 2. Добавление треков (PushFront и PushBack) ===\n");
    playlistPushFront(&playlist, "SORRY", "SIDODJI", 267);
    playlistPushFront(&playlist, "Звезда", "Группа Кино", 330);
    playlistPushFront(&playlist, "Штиль", "Ария", 402);
    playlistPushFront(&playlist, "Осколок льда", "Ария", 378);
    playlistPushBack(&playlist, "Спокойная ночь", "Группа Кино", 408);
    playlistPushBack(&playlist, "Восьмиклассница", "Группа Кино", 449);
    printf("Размер плейлиста: %zu\n", playlist.size);
    playlistPrint(&playlist);

    printf("\n=== 3. Поиск треков (playlistFind) ===\n");
    Track *found = playlistFind(&playlist, "Штиль");
    if (found != NULL)
    {
        printf("Найден: \"%s\" (%s) | %d seconds\n", found->title, found->artist, found->duration_sec);
    }
    Track *missing = playlistFind(&playlist, "Кукушка");
    if (missing == NULL)
    {
        printf("Трек \"Кукушка\" не найден (возвращён NULL).\n");
    }

    printf("\n=== 4. Разворот списка на месте (playlistReverse) ===\n");
    playlistReverse(&playlist);
    playlistPrint(&playlist);

    printf("\n=== 5. Удаление по индексу (playlistRemoveAt) ===\n");
    printf("Удаляем индекс 0 (голова):\n");
    playlistRemoveAt(&playlist, 0);
    printf("Удаляем индекс 2 (середина):\n");
    playlistRemoveAt(&playlist, 2);
    printf("Пробуем несуществующий индекс 99:");
    playlistRemoveAt(&playlist, 99);
    printf("Размер плейлиста: %zu\n", playlist.size);
    playlistPrint(&playlist);

    printf("\n=== 6. Удаление по названию (playlistRemoveByTitle) ===\n");
    printf("Удаляем \"Штиль\":\n");
    playlistRemoveByTitle(&playlist, "Штиль");
    printf("Пробуем удалить \"Неизвестный трек\":");
    playlistRemoveByTitle(&playlist, "Неизвестный трек");
    printf("Размер плейлиста: %zu\n", playlist.size);
    playlistPrint(&playlist);

    printf("\n=== 7. Полная очистка памяти (playlistFree) ===\n");
    playlistFree(&playlist);
    printf("Размер после очистки: %zu\n", playlist.size);
    playlistPrint(&playlist);

    return 0;
}
