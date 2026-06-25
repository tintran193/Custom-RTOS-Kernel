#include "kernel.h"
#include "task.h"
#include "list.h"
#include "port.h"

#include <stddef.h>

/*Current Task Head*/
TCB_t *volatile pxCurrentTCB = NULL;
/*Ready List Head*/
TCB_t *pxReadyListHead = NULL;
/*Delay List Head*/
TCB_t *pxDelayedListHead = NULL;
/* Tick Count */
volatile uint32_t xTickCount = 0;
/* Idle Task TCB - low priority */
static TCB_t xIdleTaskTCB;
/* Idle Task Stack */
static uint32_t uxIdleTaskStack[64];

/*Idle Task Function*/
void prvIdleTask(void *pvParameters)
{
    (void)pvParameters;
    for (;;)
    {
        __asm volatile("wfi");
    }
}
/* Task Delay Function */
void vTaskDelay(uint32_t xTicksToDelay)
{
    if (xTicksToDelay > 0)
    {

        vPortEnterCritical();

        /*Calculate wake time */
        pxCurrentTCB->xTicksToDelay = xTickCount + xTicksToDelay;
        pxCurrentTCB->xState = Blocked;

        /*Remove from Ready List */
        vListRemove(pxCurrentTCB, &pxReadyListHead);
        /*Insert into Delay List */
        vListInsertDelayed(pxCurrentTCB, &pxDelayedListHead);

        vPortExitCritical();

        /*Switch Context*/
        vPortYield();
    }
}

/*Increase Tick Count Function*/
void xTaskIncrementTick(void)
{
    xTickCount++;
    uint8_t xYieldRequired = 0;

    /*Check Delayed List */
    while (pxDelayedListHead != NULL)
    {
        /*Check if it's time to wake the task */
        if (xTickCount >= pxDelayedListHead->xTicksToDelay)
        {
            TCB_t *pxTaskToWake = pxDelayedListHead;

            vPortEnterCritical();

            /*Remove from Delayed List*/
            vListRemove(pxTaskToWake, &pxDelayedListHead);

            /*Insert into Ready List*/
            pxTaskToWake->xState = Ready;
            vListInsertPriority(pxTaskToWake, &pxReadyListHead);

            vPortExitCritical();
            /*Check if high priority task needs to be scheduled */
            if (pxTaskToWake->uxPriority >= pxCurrentTCB->uxPriority)
            {
                xYieldRequired = 1;
            }
            /* Continue checking the next task in the Delayed List, as there might be multiple tasks to wake up */
        }
        else
        {
            /* It's not time to wake the task yet */
            break;
        }
    }
    /*If yielding is required */
    if (xYieldRequired)
    {
        vPortYield();
    }
}

/* Task Switch Context Function */
void vTaskSwitchContext(void)
{
    vPortEnterCritical();
    if (pxReadyListHead == NULL)
    {
        pxCurrentTCB = &xIdleTaskTCB;
    }
    else
    {
        /* Check for Round Robin */
        if (pxReadyListHead->pxNext != pxReadyListHead &&
            pxReadyListHead->uxPriority == pxReadyListHead->pxNext->uxPriority)
        {

            /* Save the current head */
            TCB_t *pxOldHead = pxReadyListHead;

            /* Remove the old head from the Ready List */
            vListRemove(pxOldHead, &pxReadyListHead);

            /*Insert the old head back into the Ready List.
             * The vListInsertPriority function automatically inserts at the end of the priority group */
            vListInsertPriority(pxOldHead, &pxReadyListHead);
        }
        /*Update the current task pointer */
        pxCurrentTCB = pxReadyListHead;
    }
    vPortExitCritical();
}

/* Task Creation Function */
void xTaskCreate(void (*pxTaskCode)(void *),
                 uint32_t uxPriority,
                 uint32_t *puxStackBuffer,
                 uint32_t uxStackSize,
                 TCB_t *pxNewTCB)
{

    uint32_t *pxTopOfStack = puxStackBuffer + (uxStackSize - 1);

    pxNewTCB->pxTopOfStack = pxPortInitialiseStack(pxTopOfStack, pxTaskCode, NULL);
    pxNewTCB->uxPriority = uxPriority;
    pxNewTCB->xState = Ready;
    pxNewTCB->xTicksToDelay = 0;

    vPortEnterCritical();

    /* Insert according to priority instead of inserting at the end */
    vListInsertPriority(pxNewTCB, &pxReadyListHead);

    /* Update the current task if the newly created task has higher priority */
    if (pxCurrentTCB == NULL || uxPriority > pxCurrentTCB->uxPriority)
    {
        pxCurrentTCB = pxReadyListHead;
    }

    vPortExitCritical();
}
/* Start Scheduler Function */
void vTaskStartScheduler(void)
{
    /* Initialize the tick count */
    xTickCount = 0;

    /* Create the idle task
     * uxIdleTaskStack và xIdleTaskTCB have to be declared static at the top of task.c */
    xTaskCreate(prvIdleTask, 0, uxIdleTaskStack, 64, &xIdleTaskTCB);

    /* Setup the timer interrupt*/
    vPortSetupTimerInterrupt();

    /*Select the first task to run */
    if (pxReadyListHead != NULL)
    {
        pxCurrentTCB = pxReadyListHead;

        /* Enable SVC to start the first task */
        vPortStartFirstTask();
    }

    /*Never return*/
    for (;;)
        ;
}