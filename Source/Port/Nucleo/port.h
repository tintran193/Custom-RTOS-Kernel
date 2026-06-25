#ifndef PORT_H
#define PORT_H

#include <stdint.h>
#include "kernel.h"

/* --- THAY ĐỔI DUY NHẤT: Xung nhịp HSI mặc định của STM32F401RE là 16MHz --- */
#define configCPU_CLOCK_HZ      16000000UL  
#define configTICK_RATE_HZ      1000UL     /* 1000 ticks/giây tương đương 1ms/tick */

/* Macro ép kiểu NVIC để gọi PendSV */
#define portNVIC_INT_CTRL_REG     (*((volatile uint32_t *) 0xe000ed04))
#define portNVIC_PENDSVSET_BIT    (1UL << 28UL)

/* Khai báo biến đếm lồng ngắt */
extern uint32_t uxCriticalNesting;

/* --- API YÊU CẦU ĐỔI TASK --- */
#define vPortYield() \
{ \
    portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT; \
    __asm volatile ("dsb" ::: "memory"); \
    __asm volatile ("isb" ::: "memory"); \
}

/* --- API QUẢN LÝ CRITICAL SECTION --- */
void vPortEnterCritical(void);
void vPortExitCritical(void);

/* --- API KHỞI TẠO VÀ CHẠY --- */
uint32_t *pxPortInitialiseStack(uint32_t *pxTopOfStack, void (*pxCode)(void *), void *pvParameters);
void vPortSetupTimerInterrupt(void);
void vPortStartFirstTask(void);

#endif /* PORT_H */