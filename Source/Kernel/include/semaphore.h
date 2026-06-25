#ifndef SEMAPHORE_H
#define SEMAPHORE_H

#include "kernel.h"

/* * Khởi tạo Binary Semaphore 
 * @param pxSemaphore: Con trỏ tới cấu trúc Semaphore cần khởi tạo
 */
void vSemaphoreCreateBinary(Semaphore_t *pxSemaphore);

/* * Hàm lấy Semaphore (P operation)
 * Nếu không còn tài nguyên, Task gọi hàm này sẽ bị Blocked
 */
void xSemaphoreTake(Semaphore_t *pxSemaphore);

/* * Hàm trả Semaphore (V operation)
 * Giải phóng tài nguyên và đánh thức Task có ưu tiên cao nhất đang chờ
 */
void xSemaphoreGive(Semaphore_t *pxSemaphore);

#endif