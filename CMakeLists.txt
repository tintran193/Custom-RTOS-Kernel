cmake_minimum_required(VERSION 3.15)

# --- CẤU HÌNH TOOLCHAIN ---
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE "STATIC_LIBRARY")

# Chỉ định các trình biên dịch GNU Arm Embedded Toolchain
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_SIZE arm-none-eabi-size)

# --- KHAI BÁO PROJECT ---
project(CustomRTOS C ASM)

# --- CẤU HÌNH LỰA CHỌN PORT (TARGET BOARD) ---
# Tạo một tùy chọn biến TARGET_BOARD. Mặc định nếu không truyền sẽ là STM32 (F103)
set(TARGET_BOARD "STM32" CACHE STRING "Chọn board mục tiêu: STM32 hoặc NUCLEO")
set_property(CACHE TARGET_BOARD PROPERTY STRINGS "STM32" "NUCLEO")

message(STATUS "------------------------------------------------")
message(STATUS "--> ĐANG BIÊN DỊCH CHO BOARD: ${TARGET_BOARD}")
message(STATUS "------------------------------------------------")

# Cấu hình cờ biên dịch và các file đặc chủng theo từng dòng chip
if(TARGET_BOARD STREQUAL "NUCLEO")
    # Cấu hình cho STM32F401RE (Nucleo) - Cortex-M4 nhưng tắt FPU cứng (-mfloat-abi=soft)
    set(CPU_FLAGS "-mcpu=cortex-m4 -mthumb -mfloat-abi=soft")
    set(PORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Source/Port/Nucleo")
    set(BSP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Source/BSP/Nucleo") 
    set(LINKER_SCRIPT "${PORT_DIR}/STM32F401RETX_FLASH.ld")
else()
    # Cấu hình mặc định cho STM32F103C8 (Blue Pill) - Cortex-M3
    set(CPU_FLAGS "-mcpu=cortex-m3 -mthumb -mfloat-abi=soft")
    set(PORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Source/Port/STM32")
    set(BSP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Source/BSP/STM32")   
    set(LINKER_SCRIPT "${PORT_DIR}/STM32F103C8TX_FLASH.ld")
endif()

# --- THIẾT LẬP CÁC CỜ BIÊN DỊCH (FLAGS) ---
# C Flags: Tối ưu hóa dung lượng và hỗ trợ Debug
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${CPU_FLAGS} -Wall -fdata-sections -ffunction-sections -O0 -g3")

# ASM Flags: Cho phép sử dụng các chỉ thị tiền xử lý của C trong file .s hoặc .S
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS} ${CPU_FLAGS} -x assembler-with-cpp")

# Linker Flags: Cấu hình file .ld động dựa trên board đã chọn
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${CPU_FLAGS} -T ${LINKER_SCRIPT} -Wl,--gc-sections --specs=nosys.specs --specs=nano.specs -Wl,-Map=${PROJECT_NAME}.map")

# --- QUẢN LÝ NGUỒN VÀ HEADER (SOURCES & INCLUDES) ---
# Lấy file nhân Kernel chung
file(GLOB_RECURSE KERNEL_SRCS "Source/Kernel/*.c")

# Lấy file ứng dụng App chung
file(GLOB_RECURSE APP_SRCS    "Source/App/*.c")

# Lấy file Port động dựa trên thư mục PORT_DIR đã phân tách ở trên
# Tự động quét toàn bộ file .c, .s, .S trong thư mục Port được chỉ định
file(GLOB PORT_SRCS_C "${PORT_DIR}/*.c")
file(GLOB PORT_SRCS_ASM "${PORT_DIR}/*.s" "${PORT_DIR}/*.S")
set(PORT_SRCS ${PORT_SRCS_C} ${PORT_SRCS_ASM})
# Quét BSP động theo TARGET_BOARD
file(GLOB BSP_SRCS "${BSP_DIR}/*.c")

# Tổng hợp tất cả các nguồn dữ liệu vào một biến
set(SOURCES ${KERNEL_SRCS} ${PORT_SRCS} ${BSP_SRCS} ${APP_SRCS})

# --- 6. TẠO TARGET VÀ ĐƯỜNG DẪN HEADER ---
add_executable(${PROJECT_NAME}.elf ${SOURCES})

# Khai báo đường dẫn header linh hoạt để compiler tìm thấy port.h tương ứng
target_include_directories(${PROJECT_NAME}.elf PRIVATE 
    Source/Kernel/include
    ${PORT_DIR}
    ${BSP_DIR}      
    Source/App
)

# --- HẬU BIÊN DỊCH (POST-BUILD) ---
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_SIZE} --format=berkeley ${PROJECT_NAME}.elf
    COMMENT "Generating binary and reporting memory usage..."
)