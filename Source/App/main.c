//==================================TESTCASE1=============================
// #include "kernel.h"
// #include "task.h"
// #include "bsp.h" 

// #define STACK_SIZE 128
// uint32_t s1[STACK_SIZE], s2[STACK_SIZE], s3[STACK_SIZE];
// TCB_t t1, t2, t3;

// /* --- ĐỊNH NGHĨA CÁC TASK --- */
// void vTaskLed1(void *pvParameters) {
//     for(;;) {
//         BSP_LED_Toggle(BSP_LED_1); 
//         vTaskDelay(200);       
//     }
// }

// void vTaskLed2(void *pvParameters) {
//     for(;;) {
//         BSP_LED_Toggle(BSP_LED_2);
//         vTaskDelay(500);       
//     }
// }

// void vTaskLed3(void *pvParameters) {
//     for(;;) {
//         BSP_LED_Toggle(BSP_LED_3);
//         vTaskDelay(1000);      
//     }
// }

// int main(void) {
//     /* Khởi tạo toàn bộ phần cứng thông qua BSP */
//     BSP_LED_Init();

//     /* Tạo Task */
//     xTaskCreate(vTaskLed1, 3, s1, STACK_SIZE, &t1); 
//     xTaskCreate(vTaskLed2, 2, s2, STACK_SIZE, &t2); 
//     xTaskCreate(vTaskLed3, 1, s3, STACK_SIZE, &t3); 

//     /* Bắt đầu Scheduler */
//     vTaskStartScheduler();
    
//     for(;;);
//     return 0;
// }
//================================================================================
//=============================TESTCASE2========================
// #include <stdio.h>
// #include "kernel.h"
// #include "task.h"
// #include "semaphore.h"
// #include "bsp.h"  

// /* --- CẤU HÌNH RTOS & BIẾN TOÀN CỤC --- */
// #define STACK_SIZE 128

// // Khai báo vùng nhớ Stack cho từng Task
// uint32_t s1[STACK_SIZE];
// uint32_t s2[STACK_SIZE];
// uint32_t sRep[STACK_SIZE];

// // Khai báo Task Control Block (TCB) quản lý Task
// TCB_t t1;
// TCB_t t2;
// TCB_t tRep;

// // Tài nguyên chung cần bảo vệ và Semaphore
// volatile uint32_t guiCounter = 0;
// Semaphore_t xMutex;

// /* --- ĐỊNH NGHĨA CÁC TASK --- */

// /**
//  * @brief Hai Task song song tăng biến toàn cục guiCounter
//  * @note Sử dụng Semaphore để giải quyết bài toán Race Condition (Tranh chấp tài nguyên)
//  */
// void vTaskIncreaseCounter(void *pvParameters) {
//     (void)pvParameters;
//     for (;;) {
//         /* Độc chiếm tài nguyên bằng Semaphore */
//         xSemaphoreTake(&xMutex);
        
//         /* Thực hiện thao tác Đọc - Sửa - Ghi */
//         uint32_t temp = guiCounter;
//         temp = temp + 1;
        
              
//         guiCounter = temp;
        
//         /* Giải phóng tài nguyên */
//         xSemaphoreGive(&xMutex);
        
//         /* Nhường quyền điều khiển 10ms để Task có cùng độ ưu tiên cùng vào tranh chấp */
//         vTaskDelay(10);
//     }
// }

// /**
//  * @brief Task in kết quả định kỳ lên màn hình máy tính qua UART
//  */
// void vTaskReporter(void *pvParameters) {
//     (void)pvParameters;
//     for (;;) {
//         /* Lấy dữ liệu an toàn dưới sự bảo vệ của Semaphore */
//         xSemaphoreTake(&xMutex);
//         uint32_t currentVal = guiCounter;
//         xSemaphoreGive(&xMutex);

//         /* In ra Terminal thông qua UART1 (Đã được định tuyến bởi hàm _write trong BSP) */
//         printf("Counter: %lu\r\n", currentVal);

//         /* Chớp tắt LED 1 định kỳ để trực quan hóa trạng thái hệ thống */
//         BSP_LED_Toggle(BSP_LED_1);

//         /* Định kỳ in 500ms một lần */
//         vTaskDelay(500);
//     }
// }

// /* --- HÀM KHỞI CHẠY CHÍNH --- */
// int main(void) {
//     /* 1. Khởi tạo riêng biệt từng thành phần phần cứng qua BSP */
//     BSP_LED_Init();         // Khởi tạo các chân điều khiển LED (Port C)
//     BSP_UART1_Init(9600);   // Khởi tạo UART1 với cấu hình tốc độ 9600 bps

//     /* 2. Khởi tạo Binary Semaphore theo cấu trúc Kernel của bạn */
//     vSemaphoreCreateBinary(&xMutex);

//     /* 3. Tạo Task 1 và Task 2 có CÙNG ĐỘ ƯU TIÊN 2 để kích hoạt Round-Robin tranh chấp */
//     xTaskCreate(vTaskIncreaseCounter, 2, s1, STACK_SIZE, &t1);
//     xTaskCreate(vTaskIncreaseCounter, 2, s2, STACK_SIZE, &t2);

//     /* 4. Tạo Task báo cáo có ĐỘ ƯU TIÊN CAO HƠN (Độ ưu tiên 3) */
//     xTaskCreate(vTaskReporter, 3, sRep, STACK_SIZE, &tRep);

//     /* 5. Kích hoạt bộ lập lịch Kernel RTOS */
//     vTaskStartScheduler();

//     /* Nếu bộ lập lịch chạy đúng, code sẽ không bao giờ rơi xuống đây */
//     for (;;);
//     return 0;
// }

//====================================TESTCASE3==============================
// #include <stddef.h>
// #include "kernel.h"
// #include "task.h"
// #include "port.h"
// #include "bsp.h"

// #define STACK_SIZE 128

// /* Cấp phát bộ nhớ Stack tĩnh và cấu trúc TCB cho Task Chữ Viết (Ưu tiên THẤP) */
// uint32_t pulTaskChuStack[STACK_SIZE];
// TCB_t xTaskChuTCB;

// /* Cấp phát bộ nhớ Stack tĩnh và cấu trúc TCB cho Task Số (Ưu tiên CAO) */
// uint32_t pulTaskSoStack[STACK_SIZE];
// TCB_t xTaskSoTCB;

// /* ========================================================================== */
// /* ĐỊNH NGHĨA HÀM THỰC THI CỦA CÁC TASK                                       */
// /* ========================================================================== */

// /**
//  * @brief Task Chữ Viết - ĐỘ ƯU TIÊN THẤP (Mức 1)
//  * Nhiệm vụ: Liên tục in một dãy chữ cái từ A đến Z.
//  * Để kiểm tra khả năng bị chiếm quyền, task này sẽ cố tình in RẤT CHẬM.
//  */
// void vTaskChuViet(void *pvParameters) {
//     (void)pvParameters;
    
//     for (;;) {
//         /* Bắt đầu một chu kỳ in chuỗi chữ */
//         BSP_UART1_SendString("");
        
//         for (char c = 'A'; c <= 'Z'; c++) {
//             /* Gửi từng ký tự ra UART1 bằng hàm bare-metal */
//             BSP_UART1_SendChar(c);
            
//             for (volatile uint32_t i = 0; i < 250000; i++); 
//         }
        
//         BSP_UART1_SendString(" \r\n"); 
        
//         for (volatile uint32_t i = 0; i < 500000; i++);
//     }
// }

// /**
//  * @brief Task Số - ĐỘ ƯU TIÊN CAO (Mức 2)
//  * Nhiệm vụ: Cứ ngủ 50ms lại thức dậy một lần, nhảy vào "cướp" CPU và chèn số vào.
//  */
// void vTaskSo(void *pvParameters) {
//     (void)pvParameters;
    
//     for (;;) {
//         vTaskDelay(500); 
        
//         BSP_UART1_SendString("\r\n 12345 \r\n");
        
//         /* Chớp tắt LED 2 (PC14) để quan sát nhịp nhảy bằng mắt thường */
//         BSP_LED_Toggle(BSP_LED_2);
//     }
// }

// /* ========================================================================== */
// /* HÀM MAIN KHỞI CHẠY HỆ THỐNG                                                */
// /* ========================================================================== */
// int main(void) {
//     /* 1. Khởi tạo phần cứng thông qua các API của lớp BSP */
//     BSP_LED_Init();
//     BSP_UART1_Init(9600); 
    

//     /* 2. Đăng ký Task Chữ Viết với độ ưu tiên THẤP (Mức 1) */
//     xTaskCreate(vTaskChuViet, 
//                 1, 
//                 pulTaskChuStack, 
//                 STACK_SIZE, 
//                 &xTaskChuTCB);

//     /* 3. Đăng ký Task Số với độ ưu tiên CAO HƠN (Mức 2) */
//     xTaskCreate(vTaskSo, 
//                 2, 
//                 pulTaskSoStack, 
//                 STACK_SIZE, 
//                 &xTaskSoTCB);

//     vTaskStartScheduler();

//     /* Nếu bộ lập lịch đúng, CPU sẽ không bao giờ rơi xuống đây */
//     for (;;);
//     return 0;
// }