#include "bsp.h"

/* --- ĐỊNH NGHĨA THANH GHI BARE-METAL --- */

// Hệ thống Clock (Khối RCC)
#define RCC_AHB1ENR         (*((volatile uint32_t *)0x40023830)) // Quản lý Clock cho PORT A
#define RCC_APB2ENR         (*((volatile uint32_t *)0x40023844)) // Quản lý Clock cho USART1

// GPIO Port A (Điều khiển cả LED và chân UART1)
#define GPIOA_MODER         (*((volatile uint32_t *)0x40020000)) // Thanh ghi cấu hình Chế độ chân (Mode)
#define GPIOA_AFRH          (*((volatile uint32_t *)0x40020024)) // Thanh ghi chọn chức năng Alternate Function High
#define GPIOA_ODR           (*((volatile uint32_t *)0x40020014)) // Thanh ghi xuất dữ liệu Output

// Bộ ngoại vi USART1
#define USART1_SR           (*((volatile uint32_t *)0x40011000)) // Thanh ghi trạng thái (Status)
#define USART1_DR           (*((volatile uint32_t *)0x40011004)) // Thanh ghi dữ liệu (Data)
#define USART1_BRR          (*((volatile uint32_t *)0x40011008)) // Thanh ghi cấu hình tốc độ (Baudrate)
#define USART1_CR1          (*((volatile uint32_t *)0x4001100C)) // Thanh ghi điều khiển chính 1

// Định nghĩa Bit-Mask cho các chân LED trên PORT A
#define LED1_PIN            (1 << 5) // PA5
#define LED2_PIN            (1 << 6) // PA6
#define LED3_PIN            (1 << 7) // PA7

/**
 * @brief Hàm khởi tạo hệ thống bắt buộc của Linker Script.
 */
void SystemInit(void) {
    // Để trống do chip đang chạy mặc định ở xung nội HSI 16MHz khi reset.
}

/* ========================================================================== */
/* --- KHỞI TẠO MODULE LED (PA5, PA6, PA7) ---                              */
/* ========================================================================== */
void BSP_LED_Init(void) {
    /* 1. Bật Clock cho ngoại vi PORT A (Nằm trên Bus AHB1 - Bit 0) */
    RCC_AHB1ENR |= (1 << 0);  

    /* 2. Cấu hình chân PA5, PA6, PA7 làm General Purpose Output Mode (Mã 01)
       Mỗi chân IO trên dòng F4 chiếm đúng 2 bit trong thanh ghi MODER:
       - PA5: bit 10-11   - PA6: bit 12-13   - PA7: bit 14-15 */
    
    // Bước 2.1: Xóa sạch các bit cấu hình cũ của cả 3 chân này (từ bit 10 đến bit 15)
    GPIOA_MODER &= ~((3 << (5 * 2)) | (3 << (6 * 2)) | (3 << (7 * 2))); 
    
    // Bước 2.2: Ghi mã 01 (Chế độ Output) vào phân vùng của từng chân
    GPIOA_MODER |=  ((1 << (5 * 2)) | (1 << (6 * 2)) | (1 << (7 * 2))); 
}

/* ========================================================================== */
/* --- KHỞI TẠO MODULE UART1 (PA9 = TX, PA10 = RX) ---                      */
/* ========================================================================== */
void BSP_UART1_Init(uint32_t baudrate) {
    /* 1. Cấp xung nhịp: PORT A (AHB1ENR - Bit 0) và USART1 (APB2ENR - Bit 4) */
    RCC_AHB1ENR |= (1 << 0);   
    RCC_APB2ENR |= (1 << 4);   

    /* 2. Cấu hình chân PA9 và PA10 sang chế độ Alternate Function Mode (Mã 10)
       - PA9:  bit 18-19
       - PA10: bit 20-21 */
    GPIOA_MODER &= ~((3 << (9 * 2)) | (3 << (10 * 2))); // Xóa bit cũ mà không chạm vào vùng LED (PA5,6,7)
    GPIOA_MODER |=  ((2 << (9 * 2)) | (2 << (10 * 2))); // Ghi mã 10 (Alternate Function)

    /* 3. Định tuyến chân vào khối USART1 thông qua bộ Mux AF7 
       Vì chân PA9 và PA10 > Pin 7 nên cấu hình trên thanh ghi AFRH (Alternate Function High)
       - PA9 chiếm bit 4->7     - PA10 chiếm bit 8->11 */
    GPIOA_AFRH &= ~((0xF << ((9 - 8) * 4)) | (0xF << ((10 - 8) * 4))); // Xóa 8 bit cấu hình cũ
    GPIOA_AFRH |=  ((7 << ((9 - 8) * 4)) | (7 << ((10 - 8) * 4)));     // Ghi mã chức năng AF7 (0111)
    
    /* 4. Cấu hình Baudrate dựa trên tần số xung nhịp mặc định HSI = 16.000.000 Hz
       Công thức tính: BRR = F_CK / Baudrate */
    if (baudrate == 115200) {
        // 16000000 / (16 * 115200) = 8.68 -> Mantissa = 8 (0x8), Fraction = 0.68 * 16 = 10.88 ~ 11 (0xB)
        USART1_BRR = 0x8B; 
    } else {
        // Mặc định cấu hình cho 9600 bps
        // 16000000 / (16 * 9600) = 104.16 -> Mantissa = 104 (0x68), Fraction = 0.16 * 16 = 2.56 ~ 3 (0x3)
        USART1_BRR = 0x683; 
    }

    /* 5. Kích hoạt module USART1 (Bit 13 UE), bật Bộ phát (Bit 3 TE) và Bộ nhận (Bit 2 RE) */
    USART1_CR1 |= (1 << 13) | (1 << 3) | (1 << 2); 
}

/* ========================================================================== */
/* --- HÀM CHỨC NĂNG: ĐẢO TRẠNG THÁI LED LINH HOẠT ---                       */
/* ========================================================================== */
void BSP_LED_Toggle(BSP_LED_t led) {
    switch (led) {
        case BSP_LED_1:
            GPIOA_ODR ^= LED1_PIN; // Đảo trạng thái chân PA5
            break;
        case BSP_LED_2:
            GPIOA_ODR ^= LED2_PIN; // Đảo trạng thái chân PA6
            break;
        case BSP_LED_3:
            GPIOA_ODR ^= LED3_PIN; // Đảo trạng thái chân PA7
            break;
        default:
            break;
    }
}

/* ========================================================================== */
/* --- TÁI ĐỊNH NGHĨA HÀM _WRITE ĐỂ ĐIỀU HƯỚNG PRINTF SANG UART1 ---          */
/* ========================================================================== */
// Thêm thuộc tính __attribute__((used)) để ép trình biên dịch GCC không tối ưu xóa hàm này đi.
__attribute__((used)) int _write(int file, char *ptr, int len) {
    (void)file;
    for (int i = 0; i < len; i++) {
        /* Chờ cờ TXE (Transmit data register empty - Bit 7) của USART1_SR lên mức 1 */
        while (!(USART1_SR & (1 << 7)));
        /* Đổ 8-bit ký tự vào thanh ghi đệm dịch dữ liệu */
        USART1_DR = (ptr[i] & 0xFF);
    }
    return len; // Trả về số ký tự đã đẩy thành công lên bus
}