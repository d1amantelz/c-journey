#ifndef TASK_H
#define TASK_H

#define MAX_BUFFER_SIZE 64

/* Единица данных для обоих модулей: кольцевого буфера и кучи. */
typedef struct
{
    unsigned id;                        /* уникальный номер, назначается при создании */
    char name[MAX_BUFFER_SIZE];         /* описание задачи */
    int priority;                       /* чем больше число, тем выше приоритет (max-heap) */
    unsigned long seq;                  /* порядок поступления, разрешает ничьи по приоритету */
} Task;

#endif
