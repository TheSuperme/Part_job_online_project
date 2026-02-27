/**
 ******************************************************************************
 * @file    HW_app_v2.c
 * @brief   人体红外传感器应用层V2实现（解决蜂鸣器干扰）
 ******************************************************************************
 * @attention
 *
 * 核心改进：
 * 1. 蜂鸣器响时自动屏蔽传感器2秒，防止误触发
 * 2. 使用边沿检测，不会因为timer重置导致卡死
 * 3. 状态冷却期，防止快速振荡
 * 4. 增强防抖（50ms），过滤毛刺信号
 *
 * 工作流程：
 * State 0 → 检测到人来 → State 1 → 等待10秒刷卡
 *        → 超时蜂鸣器响 → 屏蔽传感器2秒 → State 0
 *        → 刷卡成功 → 开门/窗 → State 2 → 等待人离开
 *        → 人离开5秒后 → 关门/窗 → State 0
 *        → 或15秒超时强制关闭 → State 0
 *
 ******************************************************************************
 */

#include "HW_app_v2.h"

extern Buzzer_HandleTypeDef myBuzzer;
extern UART_HandleTypeDef huart1;

// ============ 调试开关 ============
// 要开启调试输出，取消注释下面一行:
// #define DEBUG_PIR_V2
// =====================================

/* ================== 全局变量定义 ================== */
uint8_t system_mode = 0;
uint8_t rfid_door_valid = 0;
uint8_t rfid_window_valid = 0;

uint8_t door_state = 0;
uint32_t door_timer = 0;
uint32_t door_left_time = 0;   // 人离开的时间戳

uint8_t window_state = 0;
uint32_t window_timer = 0;
uint32_t window_left_time = 0; // 人离开的时间戳

uint8_t hcsr501_ready = 0;

// PIR传感器对象
static PIR_Sensor_t pir_door;
static PIR_Sensor_t pir_window;

/**
 * @brief  初始化
 */
void HW_Init_V2(void)
{
    PIR_Init(&pir_door, GPIOB, GPIO_PIN_0);
    PIR_Init(&pir_window, GPIOB, GPIO_PIN_1);
    hcsr501_ready = 0;

    #ifdef DEBUG_PIR_V2
    my_printf(&huart1, "[HW_V2] Init complete\r\n");
    #endif
}

/**
 * @brief  门的状态机
 */
static void process_door_state(void)
{
    uint32_t now = HAL_GetTick();

    switch(door_state)
    {
        case 0: // 空闲状态
        {
            if (PIR_JustDetected(&pir_door)) // 检测到人来（上升沿）
            {
                door_state = 1;
                door_timer = now;
                rfid_door_valid = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[DOOR] 0->1: Motion detected\r\n");
                #endif
            }
            break;
        }

        case 1: // 等待刷卡（10秒超时）
        {
            if (rfid_door_valid == 1)
            {
                // 刷卡成功，开门
                rfid_door_valid = 0;
                v_open_door();
                door_state = 2;
                door_timer = now;
                door_left_time = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[DOOR] 1->2: RFID OK, opening\r\n");
                #endif
            }
            else if (now - door_timer >= 10000)
            {
                // 超时，蜂鸣器报警
                Buzzer_Beep(&myBuzzer, 3000);

                // ★ 关键：蜂鸣器响后屏蔽传感器2秒，防止误触发
                PIR_SetIgnore(&pir_door, 2000);

                door_state = 0;
				


                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[DOOR] 1->0: Timeout, ignore 2s\r\n");
                #endif
            }
            break;
        }

        case 2: // 等待人离开
        {
            // 检测人离开（下降沿）
            if (PIR_JustLeft(&pir_door))
            {
                door_left_time = now;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[DOOR] State 2: Person left, wait 5s\r\n");
                #endif
            }

            // 如果人已离开且超过5秒，关门
            if (door_left_time > 0 && (now - door_left_time >= 5000))
            {
                v_close_door();

                // ★ 新增：关门后屏蔽传感器3秒，防止舵机/电机干扰
                PIR_SetIgnore(&pir_door, 3000);

                door_state = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[DOOR] 2->0: 5s passed, closing, ignore 3s\r\n");
                #endif
            }

            // 超时保护：15秒后强制关门
            if (PIR_IsTimeout(&pir_door))
            {
                v_close_door();

                // ★ 新增：强制关门后也要屏蔽传感器3秒
                PIR_SetIgnore(&pir_door, 3000);

                door_state = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[DOOR] 2->0: Timeout, force close, ignore 3s\r\n");
                #endif
            }

            break;
        }
    }
}

/**
 * @brief  窗的状态机
 */
static void process_window_state(void)
{
    uint32_t now = HAL_GetTick();

    switch(window_state)
    {
        case 0: // 空闲状态
        {
            if (PIR_JustDetected(&pir_window))
            {
                window_state = 1;
                window_timer = now;
                rfid_window_valid = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[WINDOW] 0->1: Motion detected\r\n");
                #endif
            }
            break;
        }

        case 1: // 等待刷卡
        {
            if (rfid_window_valid == 1)
            {
                rfid_window_valid = 0;
                v_open_window();
                window_state = 2;
                window_timer = now;
                window_left_time = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[WINDOW] 1->2: RFID OK, opening\r\n");
                #endif
            }
            else if (now - window_timer >= 10000)
            {
                // ★ 关键：蜂鸣器响后屏蔽窗户传感器2秒
                Buzzer_Beep(&myBuzzer, 3000);
                PIR_SetIgnore(&pir_window, 2000);
                window_state = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[WINDOW] 1->0: Timeout, ignore 2s\r\n");
                #endif
            }
            break;
        }

        case 2: // 等待人离开
        {
            if (PIR_JustLeft(&pir_window))
            {
                window_left_time = now;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[WINDOW] State 2: Person left, wait 5s\r\n");
                #endif
            }

            if (window_left_time > 0 && (now - window_left_time >= 5000))
            {
                v_close_window();

                // ★ 新增：关窗后屏蔽传感器3秒，防止舵机/电机干扰
                PIR_SetIgnore(&pir_window, 3000);

                window_state = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[WINDOW] 2->0: 5s passed, closing, ignore 3s\r\n");
                #endif
            }

            if (PIR_IsTimeout(&pir_window))
            {
                v_close_window();

                // ★ 新增：强制关窗后也要屏蔽传感器3秒
                PIR_SetIgnore(&pir_window, 3000);

                window_state = 0;

                #ifdef DEBUG_PIR_V2
                my_printf(&huart1, "[WINDOW] 2->0: Timeout, force close, ignore 3s\r\n");
                #endif
            }

            break;
        }
    }
}

/**
 * @brief  主处理函数（主循环调用）
 */
void HW_Process_V2(void)
{
    // 只有自动模式才处理
    if (system_mode != 0) return;

    // 更新传感器状态
    PIR_Update(&pir_door);
    PIR_Update(&pir_window);

    // 更新预热状态
    if (!hcsr501_ready)
    {
        if (PIR_IsReady(&pir_door) && PIR_IsReady(&pir_window))
        {
            hcsr501_ready = 1;

            #ifdef DEBUG_PIR_V2
            my_printf(&huart1, "[HW_V2] Sensors ready\r\n");
            #endif
        }
        return; // 预热期间不处理状态机
    }

    // 处理门和窗的状态机
    process_door_state();
    process_window_state();

    // ============ 调试输出 ============
    #ifdef DEBUG_PIR_V2
    static uint32_t debug_timer = 0;
    if (HAL_GetTick() - debug_timer >= 1000)
    {
        my_printf(&huart1, "Door: state=%d, motion=%d | Window: state=%d, motion=%d\r\n",
                  door_state, PIR_IsMotionDetected(&pir_door),
                  window_state, PIR_IsMotionDetected(&pir_window));
        debug_timer = HAL_GetTick();
    }
    #endif
}
