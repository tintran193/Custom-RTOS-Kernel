#include "port.h"
#include "task.h"

/* --- ĐỊNH NGHĨA ĐỊA CHỈ THANH GHI SYSTICK & NVIC (GIỮ NGUYÊN) --- */
#define portNVIC_SYSTICK_CTRL_REG           (*((volatile uint32_t *) 0xe000e010))
#define portNVIC_SYSTICK_LOAD_REG           (*((volatile uint32_t *) 0xe000e014))
#define portNVIC_SYSTICK_CURRENT_VALUE_REG  (*((volatile uint32_t *) 0xe000e018))
#define portNVIC_SHPR3_REG                  (*((volatile uint32_t *) 0xe000ed20))

#define portMIN_INTERRUPT_PRIORITY          (255UL)
#define portPENDSV_PRI_BIT                  (portMIN_INTERRUPT_PRIORITY << 16UL)
#define portSYSTICK_PRI_BIT                 (portMIN_INTERRUPT_PRIORITY << 24UL)

uint32_t uxCriticalNesting = 0;

/* --- 1. CRITICAL SECTION --- */
void vPortEnterCritical(void) {
    __asm volatile("cpsid i" ::: "memory");
    uxCriticalNesting++;
}

void vPortExitCritical(void) {
    if (uxCriticalNesting > 0) {
        uxCriticalNesting--;
    }
    if (uxCriticalNesting == 0) {
        __asm volatile("cpsie i" ::: "memory");
    }
}

/* --- 2. KHỞI TẠO STACK CHO TASK --- */
uint32_t *pxPortInitialiseStack(uint32_t *pxTopOfStack, void (*pxCode)(void *), void *pvParameters) {
    pxTopOfStack--; 
    *pxTopOfStack = 0x01000000UL;               /* xPSR: Bật bit Thumb mode */
    pxTopOfStack--;
    *pxTopOfStack = (uint32_t)pxCode;           /* PC: Trỏ tới hàm chạy Task */
    pxTopOfStack--;
    *pxTopOfStack = 0xFFFFFFFDUL;               /* LR (EXC_RETURN): Dùng PSP */
    pxTopOfStack -= 5;                          /* R12, R3, R2, R1 */
    *pxTopOfStack = (uint32_t)pvParameters;     /* R0: Tham số */
    pxTopOfStack -= 8;                          /* R11 đến R4 */
    return pxTopOfStack;                        /* Trả về địa chỉ đỉnh stack */
}

/* --- 3. CẤU HÌNH SYSTICK --- */
void vPortSetupTimerInterrupt(void) {
    portNVIC_SHPR3_REG |= (portPENDSV_PRI_BIT | portSYSTICK_PRI_BIT);
    portNVIC_SYSTICK_LOAD_REG = (configCPU_CLOCK_HZ / configTICK_RATE_HZ) - 1UL;
    portNVIC_SYSTICK_CURRENT_VALUE_REG = 0UL;
    portNVIC_SYSTICK_CTRL_REG = (1UL << 2UL) | (1UL << 1UL) | (1UL << 0UL);
}

/* --- 4. BẮT ĐẦU TASK ĐẦU TIÊN --- */
void vPortStartFirstTask(void) __attribute__ (( naked ));
void vPortStartFirstTask(void) {
    __asm volatile (
        " ldr r0, =0xE000ED08   \n" 
        " ldr r0, [r0]          \n" 
        " ldr r0, [r0]          \n" 
        " msr msp, r0           \n" 
        " cpsie i               \n" 
        " cpsie f               \n" 
        " dsb                   \n"
        " isb                   \n"
        " svc 0                 \n" 
        " nop                   \n"
    );
}

/* --- 5. TRÌNH XỬ LÝ SVC --- */
void SVC_Handler(void) __attribute__ (( naked ));
void SVC_Handler(void) {
    __asm volatile (
        " ldr r3, =pxCurrentTCB \n" 
        " ldr r1, [r3]          \n" 
        " ldr r0, [r1]          \n" 
        " ldmia r0!, {r4-r11}   \n" 
        " msr psp, r0           \n" 
        " isb                   \n"
        " mov r0, #0            \n" 
        " msr basepri, r0       \n" 
        " orr r14, #0xd         \n" 
        " bx r14                \n" 
    );
}

/* --- 6. TRÌNH XỬ LÝ PENDSV --- */
void PendSV_Handler(void) __attribute__ (( naked ));
void PendSV_Handler(void) {
    __asm volatile (
        " mrs r0, psp           \n" 
        " isb                   \n"
        " ldr r3, =pxCurrentTCB \n" 
        " ldr r2, [r3]          \n" 
        " stmdb r0!, {r4-r11}   \n" 
        " str r0, [r2]          \n" 
        " stmdb sp!, {r3, r14}  \n" 
        " mov r0, #0            \n"
        " msr basepri, r0       \n"
        " bl vTaskSwitchContext \n" 
        " ldmia sp!, {r3, r14}  \n" 
        " ldr r1, [r3]          \n" 
        " ldr r0, [r1]          \n" 
        " ldmia r0!, {r4-r11}   \n" 
        " msr psp, r0           \n" 
        " isb                   \n"
        " bx r14                \n" 
    );
}

/* --- 7. TRÌNH XỬ LÝ SYSTICK --- */
void SysTick_Handler(void) {
    vPortEnterCritical();
    xTaskIncrementTick();
    vPortExitCritical();
}