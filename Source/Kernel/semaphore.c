#include "kernel.h"
#include "semaphore.h"
#include "task.h"
#include "list.h"
#include "port.h"

#include <stddef.h>

/*Khởi tạo Binary Semaphore */
void vSemaphoreCreateBinary(Semaphore_t *pxSemaphore) {
    if (pxSemaphore != NULL) {
        pxSemaphore->uxCount = 1; /* Binary Semaphore bắt đầu với giá trị 1 */
        pxSemaphore->pxWaitingList = NULL; /* Chưa có Task nào chờ */
    }
}

/*Hàm lấy Semaphore */
void xSemaphoreTake(Semaphore_t *pxSemaphore) {
    if (pxSemaphore != NULL) {

        vPortEnterCritical();

        if (pxSemaphore->uxCount > 0) {
            /* Semaphore còn, giảm count và tiếp tục */
            pxSemaphore->uxCount--;

            vPortExitCritical();

        } else {
            /* Semaphore đã hết, Task hiện tại phải chờ */
            pxCurrentTCB->xState = Blocked;
            /* Thêm Task vào danh sách chờ của Semaphore */
            vListInsertPriority(pxCurrentTCB, &pxSemaphore->pxWaitingList);
            /* Rút khỏi Ready List */
            vListRemove(pxCurrentTCB, &pxReadyListHead);

            vPortExitCritical();

            /* Yêu cầu đổi Task ngay lập tức */
            vPortYield(); 
        }
    }
}

/*Hàm trả Semaphore*/
void xSemaphoreGive(Semaphore_t *pxSemaphore) {

    vPortEnterCritical();

    if (pxSemaphore->pxWaitingList != NULL) {
        /* Có Task đang chờ, lấy Task có ưu tiên cao nhất ra khỏi Waiting List */
        TCB_t *pxTaskToWake = pxSemaphore->pxWaitingList;
        vListRemove(pxTaskToWake, &(pxSemaphore->pxWaitingList));

        /* Đưa Task đó trở lại Ready List */
        pxTaskToWake->xState = Ready;
        vListInsertPriority(pxTaskToWake, &pxReadyListHead);

        vPortExitCritical();

        /* Kích hoạt lập lịch lại nếu Task vừa tỉnh dậy có ưu tiên cao hơn Task hiện tại */
        vPortYield();
    } 
    else {
        /* Không có ai chờ, trả lại quyền sử dụng */
        pxSemaphore->uxCount = 1;

        vPortExitCritical();

    }
}