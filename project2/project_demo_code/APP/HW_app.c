/**
 ******************************************************************************
 * @file    HW_app.c
 * @brief   人体红外传感器应用层实现（事件驱动版）
 ******************************************************************************
 * @attention
 *
 * 工作流程：
 * 1. 门/窗传感器检测到人来（上升沿） → State 1
 * 2. 等待10秒刷卡 → 刷卡成功开门/窗 → State 2
 * 3. 等待人离开（下降沿）→ 延迟5秒 → 关门/窗 → State 0
 * 4. 安全机制：如果15秒内人未离开 → 强制关门/窗 → State 0
 *
 ******************************************************************************
 */

#include "HW_app.h"

extern Buzzer_HandleTypeDef myBuzzer;
extern UART_HandleTypeDef huart1;

// ============ 调试开关 ============
// 要开启串口调试输出，取消注释下面一行:
// #define DEBUG_PIR_SENSOR
// =====================================

/* ================== 全局变量定义 ================== */
uint8_t system_mode = 0;       // 0:自动模式, 1:手动模式
uint8_t rfid_door_valid = 0;   // 门刷卡有效标志
uint8_t rfid_window_valid = 0; // 窗刷卡有效标志

uint8_t door_state = 0;        // 门状态机：0=空闲, 1=等待刷卡, 2=等待人离开
uint32_t door_timer = 0;       // 门计时器

uint8_t window_state = 0;      // 窗状态机：0=空闲, 1=等待刷卡, 2=等待人离开
uint32_t window_timer = 0;     // 窗计时器

uint8_t hcsr501_ready = 0;     // 传感器预热完成标志

// PIR传感器对象
static PIR_Sensor_t pir_door;
static PIR_Sensor_t pir_window;

/**
 * @brief  初始化人体红外传感器
 */
void v_BodyHw_init(void)
{
    // 初始化门传感器（PB0）
    PIR_Init(&pir_door, GPIOB, GPIO_PIN_0);

    // 初始化窗传感器（PB1）
    PIR_Init(&pir_window, GPIOB, GPIO_PIN_1);

    hcsr501_ready = 0;
}

/**
 * @brief  门的自动控制逻辑（事件驱动版）
 */
static void process_door_logic(PIR_Event_t event)
{
    uint32_t now = HAL_GetTick();

    switch(door_state)
    {
        case 0: // 状态0：空闲
            if (event == PIR_EVENT_MOTION_START)
            {
                // 检测到人来
                door_state = 1;
                door_timer = now;
                rfid_door_valid = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[DOOR] State 0->1: Motion detected\r\n");
                #endif
            }
            break;

        case 1: // 状态1：等待刷卡（10秒超时）
            if (rfid_door_valid == 1)
            {
                // 刷卡成功，开门
                rfid_door_valid = 0;
                v_open_door();
                door_state = 2;
                door_timer = now;
                PIR_ResetTimeout(&pir_door); // 重置超时计时

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[DOOR] State 1->2: RFID valid, opening\r\n");
                #endif
            }
            else if (now - door_timer >= 10000)
            {
                // 10秒超时，无刷卡，报警并返回空闲
                Buzzer_Beep(&myBuzzer, 3000);
                door_state = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[DOOR] State 1->0: Timeout, beep\r\n");
                #endif
            }
            break;

        case 2: // 状态2：等待人离开
            if (event == PIR_EVENT_MOTION_END)
            {
                // 检测到人离开（下降沿），等待5秒后关门
                door_timer = now;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[DOOR] State 2: Motion ended, wait 5s\r\n");
                #endif
            }
            else if (event == PIR_EVENT_PRESENCE_TIMEOUT)
            {
                // 人持续存在超过15秒，强制关门
                v_close_door();
                door_state = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[DOOR] State 2->0: Presence timeout, force close\r\n");
                #endif
            }

            // 如果检测到人离开，且已经过了5秒，关门
            if (!PIR_IsMotionDetected(&pir_door) && (now - door_timer >= 5000))
            {
                v_close_door();
                door_state = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[DOOR] State 2->0: 5s passed, closing\r\n");
                #endif
            }
            break;
    }
}

/**
 * @brief  窗的自动控制逻辑（事件驱动版）
 */
static void process_window_logic(PIR_Event_t event)
{
    uint32_t now = HAL_GetTick();

    switch(window_state)
    {
        case 0: // 状态0：空闲
            if (event == PIR_EVENT_MOTION_START)
            {
                // 检测到人来
                window_state = 1;
                window_timer = now;
                rfid_window_valid = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[WINDOW] State 0->1: Motion detected\r\n");
                #endif
            }
            break;

        case 1: // 状态1：等待刷卡（10秒超时）
            if (rfid_window_valid == 1)
            {
                // 刷卡成功，开窗
                rfid_window_valid = 0;
                v_open_window();
                window_state = 2;
                window_timer = now;
                PIR_ResetTimeout(&pir_window);

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[WINDOW] State 1->2: RFID valid, opening\r\n");
                #endif
            }
            else if (now - window_timer >= 10000)
            {
                // 10秒超时，报警并返回空闲
                Buzzer_Beep(&myBuzzer, 3000);
                window_state = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[WINDOW] State 1->0: Timeout, beep\r\n");
                #endif
            }
            break;

        case 2: // 状态2：等待人离开
            if (event == PIR_EVENT_MOTION_END)
            {
                // 检测到人离开，等待5秒后关窗
                window_timer = now;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[WINDOW] State 2: Motion ended, wait 5s\r\n");
                #endif
            }
            else if (event == PIR_EVENT_PRESENCE_TIMEOUT)
            {
                // 强制关窗
                v_close_window();
                window_state = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[WINDOW] State 2->0: Presence timeout, force close\r\n");
                #endif
            }

            // 如果人已离开，且已经过了5秒，关窗
            if (!PIR_IsMotionDetected(&pir_window) && (now - window_timer >= 5000))
            {
                v_close_window();
                window_state = 0;

                #ifdef DEBUG_PIR_SENSOR
                my_printf(&huart1, "[WINDOW] State 2->0: 5s passed, closing\r\n");
                #endif
            }
            break;
    }
}

/**
 * @brief  人体红外传感器主处理函数（需在主循环调用）
 */
void v_hw_body_read(void)
{
    // 只有自动模式才执行
    if (system_mode != 0) return;

    // 处理门传感器
    PIR_Event_t door_event = PIR_Process(&pir_door);
    if (door_event != PIR_EVENT_NONE)
    {
        process_door_logic(door_event);
    }
    else
    {
        // 即使没有事件，也要处理超时逻辑
        process_door_logic(PIR_EVENT_NONE);
    }

    // 处理窗传感器
    PIR_Event_t window_event = PIR_Process(&pir_window);
    if (window_event != PIR_EVENT_NONE)
    {
        process_window_logic(window_event);
    }
    else
    {
        process_window_logic(PIR_EVENT_NONE);
    }

    // 更新预热状态
    if (!hcsr501_ready && PIR_IsReady(&pir_door) && PIR_IsReady(&pir_window))
    {
        hcsr501_ready = 1;
    }

    // ============ 调试输出 ============
    #ifdef DEBUG_PIR_SENSOR
    static uint32_t debug_timer = 0;
    if (HAL_GetTick() - debug_timer >= 1000) // 每1秒打印一次
    {
        my_printf(&huart1, "Door: state=%d, motion=%d, ready=%d\r\n",
                  door_state, PIR_IsMotionDetected(&pir_door), PIR_IsReady(&pir_door));
        my_printf(&huart1, "Window: state=%d, motion=%d, ready=%d\r\n\r\n",
                  window_state, PIR_IsMotionDetected(&pir_window), PIR_IsReady(&pir_window));
        debug_timer = HAL_GetTick();
    }
    #endif
}
