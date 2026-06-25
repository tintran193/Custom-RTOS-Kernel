#include "kernel.h"
#include "list.h"
#include <stddef.h>

/*Insert Task into the list based on priority */
void vListInsertPriority(TCB_t *pxNewTCB, TCB_t **ppxListHead)
{
    if (*ppxListHead == NULL)
    {
        /*Case: List is empty*/
        *ppxListHead = pxNewTCB;
        pxNewTCB->pxNext = pxNewTCB;
        pxNewTCB->pxPrev = pxNewTCB;
    }
    /* Case: New Task has higher priority than the first Task in the list */
    else if (pxNewTCB->uxPriority > (*ppxListHead)->uxPriority)
    {
        /* Get the last element of the current list (the pxPrev of the Head) */
        TCB_t *pxLast = (*ppxListHead)->pxPrev;

        pxNewTCB->pxNext = *ppxListHead;
        pxNewTCB->pxPrev = pxLast;
        pxLast->pxNext = pxNewTCB;
        (*ppxListHead)->pxPrev = pxNewTCB;
        /* Update the new Head to be the Task with the highest priority */
        *ppxListHead = pxNewTCB;
    }
    else
    {
        /* Case: Insert into the middle or end of the list */
        TCB_t *pxIterator = *ppxListHead;
        /* Iterate until we find a Task with lower priority than the new Task */
        do
        {
            pxIterator = pxIterator->pxNext;
        } while (pxIterator != *ppxListHead && pxNewTCB->uxPriority <= pxIterator->uxPriority);
        /* Insert pxNewTCB before pxIterator */
        pxNewTCB->pxNext = pxIterator;
        pxNewTCB->pxPrev = pxIterator->pxPrev;
        pxIterator->pxPrev->pxNext = pxNewTCB;
        pxIterator->pxPrev = pxNewTCB;
    }
}

/* Insert Task to the delayed list based on time */
void vListInsertDelayed(TCB_t *pxNewTCB, TCB_t **ppxListHead)
{
    if (*ppxListHead == NULL)
    {
        *ppxListHead = pxNewTCB;
        pxNewTCB->pxNext = pxNewTCB;
        pxNewTCB->pxPrev = pxNewTCB;
    }
    else if (pxNewTCB->xTicksToDelay < (*ppxListHead)->xTicksToDelay)
    {
        TCB_t *pxLast = (*ppxListHead)->pxPrev;
        pxNewTCB->pxNext = *ppxListHead;
        pxNewTCB->pxPrev = pxLast;
        pxLast->pxNext = pxNewTCB;
        (*ppxListHead)->pxPrev = pxNewTCB;
        *ppxListHead = pxNewTCB;
    }
    else
    {
        TCB_t *pxIterator = *ppxListHead;
        do
        {
            pxIterator = pxIterator->pxNext;
        } while (pxIterator != *ppxListHead && pxNewTCB->xTicksToDelay >= pxIterator->xTicksToDelay);

        pxNewTCB->pxNext = pxIterator;
        pxNewTCB->pxPrev = pxIterator->pxPrev;
        pxIterator->pxPrev->pxNext = pxNewTCB;
        pxIterator->pxPrev = pxNewTCB;
    }
}

/* Remove a Task from the list */
void vListRemove(TCB_t *pxTaskToRemove, TCB_t **ppxListHead)
{
    if (*ppxListHead == NULL || pxTaskToRemove == NULL)
        return;

    if (pxTaskToRemove->pxNext == pxTaskToRemove)
    {
        /* List has only one element */
        *ppxListHead = NULL;
    }
    else
    {
        /* Connect the previous and next elements of the Task to be removed */
        pxTaskToRemove->pxPrev->pxNext = pxTaskToRemove->pxNext;
        pxTaskToRemove->pxNext->pxPrev = pxTaskToRemove->pxPrev;
        /* If the Task to be removed is the Head of the list, update the Head */
        if (*ppxListHead == pxTaskToRemove)
        {
            *ppxListHead = pxTaskToRemove->pxNext;
        }
    }
    /* Clear the pointers of the removed Task */
    pxTaskToRemove->pxNext = NULL;
    pxTaskToRemove->pxPrev = NULL;
}