/* 檔案路徑： my_rtos_project/config/FreeRTOSConfig.h */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* --- 補充缺少的 Hook 設定 --- */
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0

/* --- Cortex-M 特有的中斷優先權設定 (極度重要) --- */
/* Cortex-M3 通常使用 3 到 4 個 bits 來設定中斷優先權，這裡以 3 bits 為例 */
#define configPRIO_BITS                         3

/* 系統最低的中斷優先權 (數字最大)。Kernel (SysTick/PendSV) 必須跑在最低優先權 */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      7

/* FreeRTOS 允許呼叫 API 的最高中斷優先權 (安全水線)。
 * 優先權高於此值 (數字小於 5) 的中斷，將不受 FreeRTOS 延遲影響，但不能使用 RTOS API！ */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5

/* 將上述邏輯數值，轉換為 ARM Cortex-M 暫存器實際需要的位移格式 (左移) */
#define configKERNEL_INTERRUPT_PRIORITY         ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* 系統基本設定 */
#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      25000000 /* 模擬器的時脈 */
#define configTICK_RATE_HZ                      1000     /* 1 毫秒一個 Tick */
#define configMAX_PRIORITIES                    5
#define configMINIMAL_STACK_SIZE                128
#define configMAX_TASK_NAME_LEN                 16
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1

/* 記憶體分配設定 */
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 32 * 1024 ) ) /* 分配 32KB 給 RTOS */

/* 啟用哪些 API (1 開啟，0 關閉) */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1

/* 替換中斷處理常式 (這是 ARM Cortex-M 的標準中斷名稱) */
// #define vPortSVCHandler     SVC_Handler
// #define xPortPendSVHandler  PendSV_Handler
// #define xPortSysTickHandler SysTick_Handler

/* --- 軟體計時器 (Software Timer) 設定 --- */
#define configUSE_TIMERS                        1

/* Timer Daemon Task 的優先權 (通常設為最高，確保計時準確) */
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )

/* Timer 指令 Queue 的長度 (背景 Task 處理計時器啟動/停止指令的緩衝區) */
#define configTIMER_QUEUE_LENGTH                5

/* Timer Daemon Task 的堆疊大小 */
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE * 2 )

#endif /* FREERTOS_CONFIG_H */