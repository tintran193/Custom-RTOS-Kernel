#include "kernel.h"
#include "timer.h"
#include "task.h"
#include "list.h"
#include "port.h"
#include <stddef.h>

/* Danh sách quản lý các Timer Task (Sắp xếp tăng dần theo xTimerExpirationTick) */
Timer_t *pxTimerListHead = NULL;

/* Hàm nội bộ: Chèn Timer vào danh sách liên kết đơn theo thứ tự thời gian tăng dần */
static void prvInsertTimerToSortedList(Timer_t *pxNewTimer) {
    /* Trường hợp 1: Danh sách trống hoặc Timer mới có thời gian hết hạn sớm nhất */
    if (pxTimerListHead == NULL || pxNewTimer->xTimerExpirationTick < pxTimerListHead->xTimerExpirationTick) {
        pxNewTimer->pxNextTimer = pxTimerListHead;
        pxTimerListHead = pxNewTimer;
    } 
    /* Trường hợp 2: Duyệt tìm vị trí thích hợp để chèn vào giữa hoặc cuối danh sách */
    else {
        Timer_t *pxCurrent = pxTimerListHead;
        while (pxCurrent->pxNextTimer != NULL && 
               pxCurrent->pxNextTimer->xTimerExpirationTick <= pxNewTimer->xTimerExpirationTick) {
            pxCurrent = pxCurrent->pxNextTimer;
        }
        pxNewTimer->pxNextTimer = pxCurrent->pxNextTimer;
        pxCurrent->pxNextTimer = pxNewTimer;
    }
}

/* --- Hàm tạo Software Timer --- */
void vTimerCreate(Timer_t *pxTimer, 
                  const char *pcTimerName,
                  uint32_t xTimerPeriodInTicks, 
                  uint8_t ucAutoReload, 
                  void *pvTimerID,
                  TimerCallbackFunction_t pxCallbackFunction) {
    if (pxTimer != NULL) {
        pxTimer->pcTimerName = pcTimerName; 
        pxTimer->xTimerPeriodInTicks = xTimerPeriodInTicks;
        pxTimer->ucAutoReload = ucAutoReload;
        pxTimer->pxCallbackFunction = pxCallbackFunction;
        pxTimer->pvTimerID = pvTimerID;
        pxTimer->pxNextTimer = NULL; 
    }
}

/* --- Hàm kích hoạt Timer --- */
void vTimerStart(Timer_t *pxTimer) {
    if (pxTimer == NULL) return;

    vPortEnterCritical();

    /* Tính toán mốc thời gian hết hạn chính xác */
    pxTimer->xTimerExpirationTick = xTickCount + pxTimer->xTimerPeriodInTicks;

    /* Để an toàn, gỡ Timer ra nếu nó đã từng nằm trong danh sách (tránh trùng lặp) */
    vTimerStop(pxTimer);

    /* Chèn Timer vào danh sách tăng dần */
    prvInsertTimerToSortedList(pxTimer);

    vPortExitCritical();
}

/* --- Gỡ Task khỏi Timer List --- */
void vTimerStop(Timer_t *pxTimer) {
    if (pxTimer == NULL || pxTimerListHead == NULL) return;

    vPortEnterCritical();

    /* Nếu Timer cần xóa nằm ngay đầu danh sách */
    if (pxTimerListHead == pxTimer) {
        pxTimerListHead = pxTimer->pxNextTimer;
    } 
    /* Nếu nằm ở thân hoặc cuối danh sách */
    else {
        Timer_t *pxCurrent = pxTimerListHead;
        while (pxCurrent->pxNextTimer != NULL && pxCurrent->pxNextTimer != pxTimer) {
            pxCurrent = pxCurrent->pxNextTimer;
        }
        if (pxCurrent->pxNextTimer != NULL) {
            pxCurrent->pxNextTimer = pxTimer->pxNextTimer;
        }
    }

    vPortExitCritical();
}

/* --- REQ-TIM-02: Timer Daemon Task xử lý ngầm --- */
void vTimerDaemonTask(void *pvParameters) {
    (void)pvParameters;
    uint32_t xCurrentTickCount;
    Timer_t *pxTimer;
    uint32_t xTicksToWait;

    for(;;) {
        xCurrentTickCount = xTickCount;

        /* Duyệt qua danh sách để xử lý toàn bộ các Timer đã đến hạn */
        while(pxTimerListHead != NULL) {
            pxTimer = pxTimerListHead;
            
            /* Sửa logic so sánh chống tràn số (Overflow-safe) */
            if((int32_t)(xCurrentTickCount - pxTimer->xTimerExpirationTick) < 0) {
                /* Timer đầu tiên chưa hết hạn -> các Timer sau chắc chắn chưa. Thoát ngay! */
                break; 
            }

            /* --- ĐÃ HẾT HẠN: XỬ LÝ --- */
            
            /* 1. Rút an toàn Timer khỏi danh sách trước khi chạy callback */
            vPortEnterCritical();
            pxTimerListHead = pxTimer->pxNextTimer;
            vPortExitCritical();

            /* 2. Thực thi hàm Callback tại ngữ cảnh Task */
            if(pxTimer->pxCallbackFunction != NULL) {
                pxTimer->pxCallbackFunction(pxTimer->pvTimerID);
            }   

            /* 3. Nếu cấu hình tự động nạp lại (Auto Reload) */
            if(pxTimer->ucAutoReload) {
                /* Tính toán mốc thời gian tiếp theo dựa trên mốc cũ để tránh trôi thời gian */
                pxTimer->xTimerExpirationTick += pxTimer->xTimerPeriodInTicks;
                
                vPortEnterCritical();
                prvInsertTimerToSortedList(pxTimer);
                vPortExitCritical();
            }
        }

        /* --- TỐI ƯU HÓA THỜI GIAN NGỦ ĐỂ TIẾT KIỆM CPU --- */
        vPortEnterCritical();
        if (pxTimerListHead != NULL) {
            /* Tính xem còn bao nhiêu lâu nữa thì Timer gần nhất sẽ hết hạn */
            xTicksToWait = pxTimerListHead->xTimerExpirationTick - xTickCount;
            if (xTicksToWait == 0) {
                xTicksToWait = 1;
            }
        } else {
            /* Nếu không có Timer nào đang chạy, ngủ dài (ví dụ 10ms) để nhường hoàn toàn CPU */
            xTicksToWait = 10; 
        }
        vPortExitCritical();

        /* Đưa Daemon Task vào trạng thái Blocked thay vì polling mù quáng */
        vTaskDelay(xTicksToWait);
    }
}