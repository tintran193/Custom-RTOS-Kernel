#ifndef QUEUE_H
#define QUEUE_H

#include <stdint.h>
#include <string.h>

typedef enum {
    QUEUE_SUCCESS = 0,
    QUEUE_FULL,
    QUEUE_EMPTY,
    QUEUE_ERROR
} QueueStatus_t;

typedef struct {
    uint8_t *pcBuffer;
    uint32_t ItemSize;
    uint32_t Length;
    uint32_t Head;
    uint32_t Tail;
    uint32_t MsgWaiting;
} Queue_t;

int QueueCreate (Queue_t *Queue, uint8_t *QueueStorage, uint32_t itemSize, uint32_t length);
QueueStatus_t QueueSend (Queue_t *Queue, const void *ItemToQueue);
QueueStatus_t QueueReceive (Queue_t *Queue, void *Buffer);
#endif // QUEUE_H