/* 檔案路徑： my_rtos_project/src/main.c */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "queue.h"   /* 新增：Queue 的 API */
#include "timers.h"  /* 新增：Timer 的 API */
#include "semphr.h"

/* --- QEMU MPS2 虛擬硬體的 UART 暫存器定義 --- */
#define UART0_ADDRESS ( 0x40004000UL )
#define UART0_DATA    ( *( ( volatile uint32_t * ) ( UART0_ADDRESS + 0UL ) ) )
#define UART0_STATE   ( *( ( volatile uint32_t * ) ( UART0_ADDRESS + 4UL ) ) )
#define UART0_CTRL    ( *( ( volatile uint32_t * ) ( UART0_ADDRESS + 8UL ) ) )
#define UART0_BAUDDIV ( *( ( volatile uint32_t * ) ( UART0_ADDRESS + 16UL ) ) )


/* 喚醒 UART 硬體 */
void uart_init( void ) {
    UART0_BAUDDIV = 16; /* 設定通訊速率 (Baud Rate) */
    UART0_CTRL = 1;     /* 關鍵！將 CTRL 設為 1，正式啟動 TX (發送) 功能 */
    
    /* 關閉 C 標準函式庫的 Buffer，確保 printf 呼叫後立刻輸出，不要卡在記憶體 */
    setvbuf(stdout, NULL, _IONBF, 0); 
}

/* 覆寫 C 語言標準函式庫的 _write，讓 printf 可以輸出到 QEMU 的終端機 */
int _write( int file, char *ptr, int len ) {
    for ( int i = 0; i < len; i++ ) {
        while ( ( UART0_STATE & 1 ) != 0 ); // 等待發送 Buffer 清空
        UART0_DATA = ptr[i];                // 把字元塞進暫存器
    }
    return len;
}

/* ========================================================================= */
/* 全域控制物件控制代碼 (Handles) */
QueueHandle_t xMotorQueue;
TimerHandle_t xWatchdogTimer;
SemaphoreHandle_t xEmergencySemaphore; /* 新增：急停用的二元號誌 */

/*模擬硬體中斷服務常式 (ISR)
 * 在真實 STM32 中，這段會寫在 EXTI_IRQHandler 裡面
 * ------------------------------------------------------------------------- */
void vSimulatedHardwareISR( void ) {
    /* 這個變數用來記錄：釋放號誌後，是否有更高優先權的任務被喚醒了？ */
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    /* 關鍵 1：在中斷裡，絕對只能呼叫字尾有 "FromISR" 的 API！ */
    xSemaphoreGiveFromISR( xEmergencySemaphore, &xHigherPriorityTaskWoken );

    /* 關鍵 2：如果剛剛的 Give 動作喚醒了 SafetyTask (它的優先權比現在被打斷的 Task 高)，
     * 則要求排程器在離開中斷的瞬間，直接進行 Context Switch，跳去執行 SafetyTask！ */
    portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

/* -------------------------------------------------------------------------
 * 急停安全任務 (最高優先權)
 * ------------------------------------------------------------------------- */
void vSafetyTask( void *pvParameters ) {
    for ( ;; ) {
        /* 死等 Semaphore。沒有中斷發生時，它完全不佔用 CPU 資源 */
        xSemaphoreTake( xEmergencySemaphore, portMAX_DELAY );

        /* 一旦中斷釋放了 Semaphore，這裡會被「瞬間」執行 */
        printf( "\n[安全系統] 🛑 偵測到硬體急停訊號！立刻切斷馬達電源！\n\n" );
    }
}

/* -------------------------------------------------------------------------
 * 軟體計時器回呼函式 (Timer Callback)
 * ------------------------------------------------------------------------- */
void vWatchdogCallback( TimerHandle_t xTimer ) {
    /* 這是由系統背景的 Timer Daemon Task 執行的。
     * 絕對不能在這裡呼叫 vTaskDelay 或等待 Queue，否則會卡死整個系統！ */
    printf( "[看門狗] 系統狀態正常，Timer 觸發 (Tick: %lu)\n", xTaskGetTickCount() );
}

/* -------------------------------------------------------------------------
 * 指令發送任務 (上位機模擬)
 * ------------------------------------------------------------------------- */
void vCommanderTask( void *pvParameters ) {
    uint32_t ulTargetPosition = 1000;
    uint8_t ucLoopCount = 0;

    for ( ;; ) {
        vTaskDelay( pdMS_TO_TICKS( 1000 ) );
        ulTargetPosition += 50;
        xQueueSend( xMotorQueue, &ulTargetPosition, 0 );
        printf( "[上位機] 發送新目標座標: %lu\n", ulTargetPosition );

        /* 模擬：每送 5 次座標，機械手臂就不小心撞到極限開關，觸發硬體中斷 */
        ucLoopCount++;
        if ( ucLoopCount >= 5 ) {
            printf( "[硬體層] ⚠️ 撞到極限開關，觸發硬體中斷 (ISR)！\n" );
            vSimulatedHardwareISR();
            ucLoopCount = 0; /* 歸零重新計數 */
        }
    }
}

/* -------------------------------------------------------------------------
 * 馬達控制任務 (底層驅動)
 * ------------------------------------------------------------------------- */
void vMotorTask( void *pvParameters ) {
    uint32_t ulReceivedPosition;

    for ( ;; ) {
        /* 死等 Queue 裡面的資料 (portMAX_DELAY 代表沒資料就一直睡覺讓出 CPU) */
        if( xQueueReceive( xMotorQueue, &ulReceivedPosition, portMAX_DELAY ) == pdPASS ) {
            /* 瞬間被喚醒並收到資料 */
            printf( "[馬達層] 收到座標 %lu，開始執行 PID 迴圈...\n\n", ulReceivedPosition );
        }
    }
}


/* --- 你的 RTOS 任務 --- */
// void vMyFirstTask( void *pvParameters ) {
//     for ( ;; ) {
//         printf( "[系統狀態] Hello from Scratch! RTOS Tick: %lu\n", xTaskGetTickCount() );
//         vTaskDelay( pdMS_TO_TICKS( 1000 ) ); // 睡 1 秒
//     }
// }

/* --- 安撫 QEMU startup 檔案的空中斷 --- */
void TIMER0_Handler( void ) {}
void TIMER1_Handler( void ) {}


int main( void ) {
    uart_init();

/* 1. 建立 Queue (長度為 5，每個項目是一個 uint32_t 的大小) */
    xMotorQueue = xQueueCreate( 5, sizeof( uint32_t ) );

    /* 2. 建立 Software Timer 
     * 參數: 名稱, 週期(Tick數), 是否自動重載(pdTRUE為週期性), ID, Callback函式 */
    xWatchdogTimer = xTimerCreate( "Watchdog", pdMS_TO_TICKS( 3000 ), pdTRUE, (void*)0, vWatchdogCallback );
    
    xEmergencySemaphore = xSemaphoreCreateBinary();

    if ( xMotorQueue != NULL && xWatchdogTimer != NULL && xEmergencySemaphore != NULL ) {
        xTimerStart( xWatchdogTimer, 0 );

/* 建立 Tasks，注意優先權分配：
         * Safety(3) 最高 -> Motor(2) -> Commander(1) 最低 */
        xTaskCreate( vSafetyTask, "Safety", 256, NULL, 3, NULL );
        xTaskCreate( vMotorTask, "Motor", 256, NULL, 2, NULL );
        xTaskCreate( vCommanderTask, "Cmd", 256, NULL, 1, NULL );

        /* 啟動排程器，交出 CPU 控制權 */
        vTaskStartScheduler();
    } else {
        printf( "系統物件建立失敗 (可能 Heap 記憶體不足)！\n" );
    }

    return 0;
}