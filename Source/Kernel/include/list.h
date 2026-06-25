#ifndef LIST_H
#define LIST_H

#include "kernel.h"

/* ======================================================================
 * List API
 * ====================================================================== */
/*Insert Task into the list based on priority */
void vListInsertPriority(TCB_t *pxNewTCB, TCB_t **ppxListHead);
/*Insert Task to the delayed list based on time */
void vListInsertDelayed(TCB_t *pxNewTCB, TCB_t **ppxListHead);
/* Remove a Task from the list */
void vListRemove(TCB_t *pxTaskToRemove, TCB_t **ppxListHead);

#endif