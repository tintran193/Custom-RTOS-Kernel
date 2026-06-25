#ifndef TASK_H
#define TASK_H

#include "kernel.h"

/* ======================================================================
 * Kernel Globals
 * ====================================================================== */
extern TCB_t *volatile pxCurrentTCB;
extern TCB_t *pxReadyListHead;
extern volatile uint32_t xTickCount;

/* ======================================================================
 * Task API
 * ====================================================================== */
void xTaskCreate(void (*pxTaskCode)(void *),
                 uint32_t uxPriority,
                 uint32_t *puxStackBuffer,
                 uint32_t uxStackSize,
                 TCB_t *pxNewTCB);
void vTaskDelay(uint32_t xTicksToDelay);
void vTaskStartScheduler(void);

/* ======================================================================
 * Internal Kernel Functions
 * ====================================================================== */
void vTaskSwitchContext(void);
void xTaskIncrementTick(void);

#endif