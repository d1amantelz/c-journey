#include <stdio.h>
#include "task.h"
#include "ring_buffer.h"
#include "heap.h"
#include "utils.h"

#define RECEIVER_CAPACITY 5
#define HEAP_INIT_CAPACITY 4
#define MIN_PRIORITY 1
#define MAX_PRIORITY 10

/* Печатает одну задачу с подписью, чтобы меню не дублировало формат. */
static void printTask(const Task *task, const char *label)
{
    printf("\n%s id=%u | name=%s | priority=%d | seq=%lu\n",
           label,
           task->id,
           task->name,
           task->priority,
           task->seq);
}

int main(void)
{
    RingBuffer rb;
    BinaryHeap heap;

    if (rbInit(&rb, RECEIVER_CAPACITY))
    {
        printf("\nFailed to initialize the receiver. Exiting.\n");
        goto cleanup;
    }

    if (heapInit(&heap, HEAP_INIT_CAPACITY))
    {
        printf("\nFailed to initialize the planner. Exiting.\n");
        goto cleanup;
    }

    unsigned nextId = 1;
    unsigned long nextSeq = 1;
    int choice = -1;

    while (choice != 0)
    {
        printf("\n1. Add a task to the receiver\n"
               "2. Move one task to the planner\n"
               "3. Move all tasks to the planner\n"
               "4. Execute the highest-priority task\n"
               "5. Peek at the next tasks\n"
               "6. Show both queues\n"
               "0. Exit\n"
               ">> ");

        choice = getInt();

        switch (choice)
        {
        case 1:
        {
            if (rbIsFull(&rb))
            {
                printf("\nReceiver is full. Move tasks to the planner first.\n");
                break;
            }

            Task task;
            task.id = nextId;
            task.seq = nextSeq;
            printf("\nEnter the task name (max 63 characters): ");
            getString(task.name, MAX_BUFFER_SIZE);

            if (task.name[0] == '\0')
            {
                printf("\nTask name must not be empty.\n");
                break;
            }

            printf("\nEnter the task priority (%d-%d): ", MIN_PRIORITY, MAX_PRIORITY);
            int priority = getInt();

            if (priority < MIN_PRIORITY || priority > MAX_PRIORITY)
            {
                printf("\nPriority must be between %d and %d.\n",
                       MIN_PRIORITY,
                       MAX_PRIORITY);
                break;
            }

            task.priority = priority;

            if (rbPush(&rb, &task))
            {
                printf("\nFailed to add the task: invalid argument.\n");
                break;
            }

            nextSeq++;
            nextId++;
            break;
        }
        case 2:
        {
            if (rbIsEmpty(&rb))
            {
                printf("\nReceiver is empty. Add more tasks first.\n");
                break;
            }

            Task transfer;

            if (rbPeek(&rb, &transfer))
            {
                printf("\nFailed to read a task from the receiver.\n");
                break;
            }

            if (heapPush(&heap, &transfer))
            {
                printf("\nFailed to add the task to the planner. Task stays in the receiver.\n");
                break;
            }

            if (rbPop(&rb, &transfer))
            {
                printf("\nFailed to remove the task from the receiver.\n");
                break;
            }

            printf("\nTask moved to the planner.\n");
            break;
        }
        case 3:
        {
            Task transfer;
            int count = 0;
            while (!rbIsEmpty(&rb))
            {
                if (rbPeek(&rb, &transfer))
                {
                    printf("\nFailed to read a task from the receiver.\n");
                    break;
                }

                if (heapPush(&heap, &transfer))
                {
                    printf("\nFailed to add a task to the planner.\n");
                    break;
                }

                if (rbPop(&rb, &transfer))
                {
                    printf("\nFailed to remove the task from the receiver.\n");
                    break;
                }

                count++;
            }

            printf("\nTasks moved: %d\n", count);
            break;
        }
        case 4:
        {
            if (heapIsEmpty(&heap))
            {
                printf("\nPlanner is empty. Move tasks from the receiver first.\n");
                break;
            }

            Task execute;

            if (heapPop(&heap, &execute))
            {
                printf("\nFailed to read a task from the planner.\n");
                break;
            }

            printTask(&execute, "Executed:");
            break;
        }
        case 5:
        {
            Task receive;
            Task execute;

            if (rbPeek(&rb, &receive))
            {
                printf("\nReceiver is empty. Add more tasks first.\n");
            }
            else
            {
                printTask(&receive, "Next to receive:");
            }

            if (heapPeek(&heap, &execute))
            {
                printf("\nPlanner is empty. Move tasks from the receiver first.\n");
            }
            else
            {
                printTask(&execute, "Next to execute:");
            }

            break;
        }
        case 6:
        {
            rbPrint(&rb);
            heapPrint(&heap);
            break;
        }
        case 0:
        {
            goto cleanup;
        }
        default:
            printf("\nInvalid input. Try again.\n");
        }
    }

cleanup:
    rbFree(&rb);
    heapFree(&heap);
    return 0;
}
