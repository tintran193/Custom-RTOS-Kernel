#include "bsp.h"
#include <stddef.h>

/* ======================================================================
 * Define hardware registers and pins for STM32F103C8T6 (Blue Pill)
 * ====================================================================== */
/* Clock Control */
#define RCC_APB2ENR (*((volatile uint32_t *)0x40021018))
/* GPIO Port*/
#define GPIOA_CRH (*((volatile uint32_t *)0x40010804))

#define GPIOC_CRH (*((volatile uint32_t *)0x40011004))
#define GPIOC_ODR (*((volatile uint32_t *)0x4001100C))

/*USART1*/
#define USART1_SR (*((volatile uint32_t *)0x40013800))
#define USART1_DR (*((volatile uint32_t *)0x40013804))
#define USART1_BRR (*((volatile uint32_t *)0x40013808))
#define USART1_CR1 (*((volatile uint32_t *)0x4001380C))

/* LED Pins Definition */
#define LED1_PIN (1 << 13) // PC13
#define LED2_PIN (1 << 14) // PC14
#define LED3_PIN (1 << 15) // PC15

/* ======================================================================
 * Initialization Functions
 * ====================================================================== */
void SystemInit(void)
{
}

/*LED initialization*/
void BSP_LED_Init(void)
{
    RCC_APB2ENR |= (1 << 4); /*Enable Port C*/

    /*Configure GPIO pins as output, Push-Pull, 2MHz */
    GPIOC_CRH &= ~(0xFFF00000);
    GPIOC_CRH |= (0x22200000);
}
/*UART1 initialization*/
void BSP_UART1_Init(uint32_t baudrate)
{
    RCC_APB2ENR |= (1 << 2) | (1 << 14); /*Enable GPIOA and USART1*/

    /* Configure GPIO pins for USART1 (PA9: TX, PA10: RX) */
    GPIOA_CRH &= ~0x00000FF0;
    GPIOA_CRH |= 0x000004B0;

    /* Configure Baudrate */
    if (baudrate == 115200)
    {
        /* 8000000 / (16 * 115200) = 4.34 -> Mantissa = 4 (0x4), Fraction = 0.34 * 16 = 5.44 ~ 5 (0x5) */
        USART1_BRR = 0x45;
    }
    else
    {
        /* Default for 9600 bps */
        USART1_BRR = 0x341;
    }

    /* Enable USART1, Transmitter (TE), Receiver (RE) */
    USART1_CR1 |= (1 << 13) | (1 << 3) | (1 << 2);
}
/* ======================================================================
 * Application Functions
 * ====================================================================== */
/*Toggle LED Function*/
void BSP_LED_Toggle(BSP_LED_t led)
{
    switch (led)
    {
    case BSP_LED_1:
        GPIOC_ODR ^= LED1_PIN;
        break;
    case BSP_LED_2:
        GPIOC_ODR ^= LED2_PIN;
        break;
    case BSP_LED_3:
        GPIOC_ODR ^= LED3_PIN;
        break;
    default:
        break;
    }
}

/*Redefine _write function for printf redirection */
int _write(int file, char *ptr, int len)
{
    (void)file;
    for (int i = 0; i < len; i++)
    {
        /* Wait for the data register to be empty (Bit 7 TXE) */
        while (!(USART1_SR & (1 << 7)))
            ;
        /* Write the character to be transmitted */
        USART1_DR = (ptr[i] & 0xFF);
    }
    return len;
}

/* Send a single character via UART1 Function */
void BSP_UART1_SendChar(char c)
{
    /* Wait for the data register to be empty (Bit 7 TXE) */
    while (!(USART1_SR & (1 << 7)))
        ;
    /* Write the character to be transmitted */
    USART1_DR = (c & 0xFF);
}

/* Send a string via UART1 Function */
void BSP_UART1_SendString(const char *str)
{
    while (str != NULL && *str != '\0')
    {
        while (!(USART1_SR & (1 << 7)))
            ;
        USART1_DR = (*str & 0xFF);
        str++;
    }
}