#ifndef BSP_H
#define BSP_H

#include <stdint.h>

/**
 * @brief Enumeration for LED identifiers
 */
typedef enum
{
    BSP_LED_1 = 0,
    BSP_LED_2,
    BSP_LED_3
} BSP_LED_t;

/* ======================================================================
 * BSP API
 * ====================================================================== */
void SystemInit(void);
void BSP_LED_Init(void);
void BSP_UART1_Init(uint32_t baudrate);

void BSP_LED_Toggle(BSP_LED_t led);
void BSP_UART1_SendChar(char c);
void BSP_UART1_SendString(const char *str);
#endif