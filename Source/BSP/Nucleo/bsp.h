#ifndef BSP_H
#define BSP_H

#include <stdint.h>

/* --- ĐỊNH NGHĨA CÁC ĐỐI TƯỢNG LED ĐỂ APP GỌI TƯỜNG MINH --- */
typedef enum {
    BSP_LED_1 = 0,  /* LED On-board (PA5) - Nhấp nháy nhanh */
    BSP_LED_2,      /* LED ngoài 1 (PA6)  - Nhấp nháy vừa */
    BSP_LED_3       /* LED ngoài 2 (PA7)  - Nhấp nháy chậm */
} BSP_LED_t;

/* --- API QUẢN LÝ HỆ THỐNG & NGOẠI VI --- */
void SystemInit(void);
/* Khởi tạo phần cứng cho LED */
void BSP_LED_Init(void);
/*Khởi tạo phần cứng cho UART1*/
void BSP_UART1_Init(uint32_t baudrate);

/* --- API CHỨC NĂNG --- */
void BSP_LED_Toggle(BSP_LED_t led);

#endif /* BSP_H */