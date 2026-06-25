#ifndef PORT_H
#define PORT_H

#include <stdint.h>
#include "kernel.h"

/*Config CPU clock and tick rate */
#define configCPU_CLOCK_HZ 8000000UL
#define configTICK_RATE_HZ 1000UL /* 1000Hz - 1ms/tick */

/*Macro for NVIC interrupt control register */
#define portNVIC_INT_CTRL_REG (*((volatile uint32_t *)0xe000ed04)) /* Interrupt Control and State Register */
#define portNVIC_PENDSVSET_BIT (1UL << 28UL)                       /*Pendsv vector bit*/

/*Critical nesting count */
extern uint32_t uxCriticalNesting;

/* ======================================================================
 * Port API
 * ====================================================================== */
/*Set PendSV bit to request a context switch */
#define vPortYield()                                    \
    {                                                   \
        portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT; \
        __asm volatile("dsb" ::: "memory");             \
        __asm volatile("isb" ::: "memory");             \
    }

/*Critical Section Management*/
void vPortEnterCritical(void);
void vPortExitCritical(void);

/*Initialization, Setup and Start*/
uint32_t *pxPortInitialiseStack(uint32_t *pxTopOfStack, void (*pxCode)(void *), void *pvParameters);
void vPortSetupTimerInterrupt(void);
void vPortStartFirstTask(void);

#endif /* PORT_H */