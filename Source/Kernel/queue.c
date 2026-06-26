#include "queue.h"
#include "port.h"

int QueueCreate (Queue_t *Queue, uint8_t *QueueStorage, uint32_t itemSize, uint32_t length) {
    if (Queue == NULL || QueueStorage == NULL || itemSize == 0 || length == 0) {
        return 0;
    }

    Queue->pcBuffer = QueueStorage;
    Queue->ItemSize = itemSize;
    Queue->Length = length;
    Queue->Head = 0;
    Queue->Tail = 0;
    Queue->MsgWaiting = 0;
    return 1;
}

QueueStatus_t QueueSend (Queue_t *Queue, const void *ItemToQueue) {
    if (Queue == NULL || ItemToQueue == NULL) {
        return QUEUE_ERROR;
    }
    
    vPortEnterCritical();
    if (Queue->MsgWaiting >= Queue->Length) { /*< Queue is full */
        vPortExitCritical();
        return QUEUE_FULL;
    }

    uint8_t *pcWriteTo = Queue->pcBuffer + (Queue->Head * Queue->ItemSize);
    memcpy((void*)pcWriteTo, ItemToQueue, Queue->ItemSize);

    Queue->Head++;
    if (Queue->Head >= Queue->Length) {
        Queue->Head = 0;
    }

    Queue->MsgWaiting++;
    vPortExitCritical();
    return QUEUE_SUCCESS;
}

QueueStatus_t QueueReceive (Queue_t *Queue, void *Buffer) {
    if (Queue == NULL || Buffer == NULL) {
        return QUEUE_ERROR;
    }

    vPortEnterCritical();
    if (Queue->MsgWaiting == 0) { /*< Queue is empty */
        vPortExitCritical();
        return QUEUE_EMPTY;
    }

    uint8_t *pcReadFrom = Queue->pcBuffer + (Queue->Tail * Queue->ItemSize);
    memcpy(Buffer, (void*)pcReadFrom, Queue->ItemSize);

    Queue->Tail++;
    if (Queue->Tail >= Queue->Length) {
        Queue->Tail = 0;
    }

    Queue->MsgWaiting--;
    vPortExitCritical();
    return QUEUE_SUCCESS;
}