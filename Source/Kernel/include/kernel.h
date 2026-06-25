#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>

/* ======================================================================
 * Task States
 * ====================================================================== */
typedef enum
{
    Ready = 0,
    Running,
    Blocked,
    Suspended
} TaskState_t;

/* ======================================================================
 * Task Control Block (TCB)
 * ====================================================================== */
typedef struct TCB
{
    volatile uint32_t *pxTopOfStack; /* Saved SP (OFFSET 0).  */
    struct TCB *pxNext;              /* Next Task pointer     */
    struct TCB *pxPrev;              /* Previous Task pointer */
    uint32_t xTicksToDelay;          /* Delay Ticks           */
    uint32_t uxPriority;             /*Task Priority: 0 = lowest, 31 = highest */
    TaskState_t xState;              /* Current state of the Task */
} TCB_t;

/* ==========================================================================
 * Semaphore Structure
 * ========================================================================== */
typedef struct
{
    uint32_t uxCount;     /* Number of available semaphore tokens */
    TCB_t *pxWaitingList; /* Linked list containing tasks waiting for the semaphore */
} Semaphore_t;

#endif /* KERNEL_H */