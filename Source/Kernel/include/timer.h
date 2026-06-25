#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* ========================================================================== */
/* ĐỊNH NGHĨA PHẦN TỬ CON TRỎ HÀM CALLBACK                                    */
/* ========================================================================== */
/* Con trỏ hàm trỏ tới hàm xử lý sự kiện khi Timer hết hạn. 
   Tham số pvTimerID giúp phân biệt giữa các Timer nếu dùng chung 1 callback */
typedef void (*TimerCallbackFunction_t)(void *pvTimerID);

/* ========================================================================== */
/* CẤU TRÚC DỮ LIỆU SOFTWARE TIMER (REQ-TIM-01)                               */
/* ========================================================================== */
typedef struct xTIMER {
    const char *pcTimerName;             /* Tên của Timer (Dùng để debug hệ thống) */
    uint32_t xTimerPeriodInTicks;        /* Chu kỳ của Timer tính bằng đơn vị Tick của hệ thống */
    uint32_t xTimerExpirationTick;       /* Mốc thời gian (Tick tuyệt đối) mà Timer sẽ hết hạn */
    uint8_t ucAutoReload;                /* Cờ cấu hình: 1 = Tự động nạp lại liên tục, 0 = Chạy 1 lần (One-Shot) */
    void *pvTimerID;                     /* ID hoặc tham số truyền vào hàm Callback khi hết giờ */
    TimerCallbackFunction_t pxCallbackFunction; /* Con trỏ hàm trỏ tới hàm xử lý Callback */
    struct xTIMER *pxNextTimer;          /* Con trỏ liên kết đơn để xâu chuỗi danh sách quản lý Timer tăng dần */
} Timer_t;

/* ========================================================================== */
/* NGUYÊN MẪU CÁC HÀM GIAO TIẾP (API FUNCTIONS)                               */
/* ========================================================================== */

/**
 * @brief Hàm khởi tạo cấu trúc dữ liệu cho một Software Timer ảo.
 * * @param pxTimer                 Con trỏ trỏ tới phân vùng bộ nhớ cấp phát cho Timer.
 * @param pcTimerName             Chuỗi ký tự đặt tên cho Timer.
 * @param xTimerPeriodInTicks     Thời gian chu kỳ (đơn vị ticks).
 * @param ucAutoReload            Mã thiết lập chế độ chạy (1: Auto-Reload, 0: One-Shot).
 * @param pvTimerID               Tham số ID đính kèm để truyền vào callback.
 * @param pxCallbackFunction      Con trỏ hàm xử lý sự kiện hết giờ.
 */
void vTimerCreate(Timer_t *pxTimer, 
                  const char *pcTimerName,
                  uint32_t xTimerPeriodInTicks, 
                  uint8_t ucAutoReload, 
                  void *pvTimerID,
                  TimerCallbackFunction_t pxCallbackFunction);

/**
 * @brief Kích hoạt (Start) hoặc kích hoạt lại (Reset) một Software Timer.
 * @note  Hàm này sẽ tính toán mốc xTimerExpirationTick = xTickCount + xTimerPeriodInTicks
 * và đưa Timer vào danh sách quản lý theo thứ tự thời gian tăng dần.
 * * @param pxTimer Con trỏ trỏ tới Timer cần kích hoạt.
 */
void vTimerStart(Timer_t *pxTimer);

/**
 * @brief Dừng (Stop) một Software Timer đang chạy ngầm.
 * @note  Hàm này sẽ an toàn rút Timer ra khỏi danh sách quản lý của Kernel.
 * * @param pxTimer Con trỏ trỏ tới Timer cần dừng.
 */
void vTimerStop(Timer_t *pxTimer);

/* ========================================================================== */
/* SYSTEM TASK: TIMER DAEMON TASK (REQ-TIM-02)                                */
/* ========================================================================== */
/**
 * @brief Task hệ thống chạy ngầm để quét và thực thi các hàm Callback của Timer.
 * @note  Task này cần được đăng ký vào bộ lập lịch bằng hàm xTaskCreate() trong main.c
 * với mức độ ưu tiên (Priority) cao nhất hoặc gần cao nhất hệ thống.
 * * @param pvParameters Tham số đầu vào mặc định của Task (thường truyền NULL).
 */
void vTimerDaemonTask(void *pvParameters);

#endif /* TIMER_H */