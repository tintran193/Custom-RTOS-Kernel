#include "port.h"
#include "task.h"

/*Define NVIC and SYSTICK registers */
#define portNVIC_SYSTICK_CTRL_REG (*((volatile uint32_t *)0xe000e010))
#define portNVIC_SYSTICK_LOAD_REG (*((volatile uint32_t *)0xe000e014))
#define portNVIC_SYSTICK_CURRENT_VALUE_REG (*((volatile uint32_t *)0xe000e018))
#define portNVIC_SHPR3_REG (*((volatile uint32_t *)0xe000ed20))

/*Lowest interrupt priority for PendSV and SysTick */
#define portMIN_INTERRUPT_PRIORITY (255UL)
#define portPENDSV_PRI_BIT (portMIN_INTERRUPT_PRIORITY << 16UL)
#define portSYSTICK_PRI_BIT (portMIN_INTERRUPT_PRIORITY << 24UL)

/* Critical nesting count */
uint32_t uxCriticalNesting = 0;

/*Enter Critical Section */
void vPortEnterCritical(void)
{
    __asm volatile("cpsid i" ::: "memory");
    uxCriticalNesting++;
}
/*Exit Critical Section */
void vPortExitCritical(void)
{
    if (uxCriticalNesting > 0)
    {
        uxCriticalNesting--;
    }
    if (uxCriticalNesting == 0)
    {
        __asm volatile("cpsie i" ::: "memory");
    }
}

/*Initialize Stack for Task */
/* Simulate the stack frame as it would be after a context switch */
uint32_t *pxPortInitialiseStack(uint32_t *pxTopOfStack, void (*pxCode)(void *), void *pvParameters)
{

    pxTopOfStack--;

    *pxTopOfStack = 0x01000000UL; /* xPSR: Enable Thumb mode */
    pxTopOfStack--;
    *pxTopOfStack = (uint32_t)pxCode; /* PC: Pointer to the task function */
    pxTopOfStack--;
    *pxTopOfStack = 0xFFFFFFFDUL;           /* LR (EXC_RETURN): Return to Thread mode, use PSP */
    pxTopOfStack -= 5;                      /* Skip R12, R3, R2, R1 */
    *pxTopOfStack = (uint32_t)pvParameters; /* R0: Task function parameter */
    pxTopOfStack -= 8;                      /* Skip R11 to R4 */

    return pxTopOfStack;
}

/*Configure Timer Interrupt */
void vPortSetupTimerInterrupt(void)
{
    /* Set PendSV and SysTick to the lowest interrupt priority*/
    portNVIC_SHPR3_REG |= (portPENDSV_PRI_BIT | portSYSTICK_PRI_BIT);

    /*Configure SysTick*/
    portNVIC_SYSTICK_LOAD_REG = (configCPU_CLOCK_HZ / configTICK_RATE_HZ) - 1UL;
    portNVIC_SYSTICK_CURRENT_VALUE_REG = 0UL;

    /* Enable SysTick: Bit 2 (Core Clock), Bit 1 (Tick Int Enable), Bit 0 (SysTick Enable) */
    portNVIC_SYSTICK_CTRL_REG = (1UL << 2UL) | (1UL << 1UL) | (1UL << 0UL);
}

/*Start First Task */
void vPortStartFirstTask(void) __attribute__((naked));
void vPortStartFirstTask(void)
{
    __asm volatile(
        " ldr r0, =0xE000ED08   \n" /* Read the Vector Table Offset Register (VTOR) */
        " ldr r0, [r0]          \n"
        " ldr r0, [r0]          \n" /* The first value in the Vector Table is the MSP */
        " msr msp, r0           \n" /* Reset MSP to the initial value */
        " cpsie i               \n" /* Enable local interrupts */
        " cpsie f               \n" /* Enable fault interrupts */
        " dsb                   \n"
        " isb                   \n"
        " svc 0                 \n" /* Call the SVC function to load the first task */
        " nop                   \n");
}

/*SVC Handler - run the first task */
void SVC_Handler(void) __attribute__((naked));
void SVC_Handler(void)
{
    __asm volatile(
        " ldr r3, =pxCurrentTCB \n" /* point r3 into the pxCurrentTCB variable */
        " ldr r1, [r3]          \n" /* Load the address of the current TCB into r1 */
        " ldr r0, [r1]          \n" /* Load the pxTopOfStack (first element of the TCB) into r0 */
        " ldmia r0!, {r4-r11}   \n" /* Restore the R4-R11 registers from the Task's stack */
        " msr psp, r0           \n" /* Load the new stack pointer into PSP  */
        " isb                   \n"
        " mov r0, #0            \n"
        " msr basepri, r0       \n" /* Unlock all interrupt priorities */
        " orr r14, #0xd         \n" /* Exit code (Return to Thread mode + Use PSP) */
        " bx r14                \n" /* Exit interrupt and jump to the first task */
    );
}

/* PendSV Handler - handle context switching */
void PendSV_Handler(void) __attribute__((naked));
void PendSV_Handler(void)
{
    __asm volatile(
        " mrs r0, psp           \n" /*Save current context */
        " isb                   \n"
        " ldr r3, =pxCurrentTCB \n"
        " ldr r2, [r3]          \n"

        " stmdb r0!, {r4-r11}   \n"
        " str r0, [r2]          \n"

        " stmdb sp!, {r3, r14}  \n" /* Push r3 and LR onto the Main Stack for safety before calling the C function */
        " mov r0, #0            \n"
        " msr basepri, r0       \n"
        " bl vTaskSwitchContext \n" /* CALL C FUNCTION: Select the next Task (update pxCurrentTCB) */
        " ldmia sp!, {r3, r14}  \n" /* Pop r3 and LR */

        " ldr r1, [r3]          \n" /*Restore new context */
        " ldr r0, [r1]          \n"
        " ldmia r0!, {r4-r11}   \n"
        " msr psp, r0           \n"
        " isb                   \n"
        " bx r14                \n" /* Jump to the new Task */
    );
}

/*SysTick Handler - handle the SysTick interrupt */
void SysTick_Handler(void)
{
    vPortEnterCritical();

    /*Increment the tick count*/
    xTaskIncrementTick();

    vPortExitCritical();
}