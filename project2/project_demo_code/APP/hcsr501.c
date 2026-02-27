/**
 ******************************************************************************
 * @file    hcsr501.c
 * @brief   HC-SR501 人体红外传感器驱动库实现
 ******************************************************************************
 */

#include "hcsr501.h"

/**
 * @brief  初始化PIR传感器
 */
void PIR_Init(PIR_Sensor_t* pir, GPIO_TypeDef* port, uint16_t pin)
{
    pir->gpio_port = port;
    pir->gpio_pin = pin;

    pir->current_state = 0;
    pir->last_state = 0;
    pir->stable_state = 0;

    pir->init_time = HAL_GetTick();
    pir->debounce_start = 0;
    pir->motion_start_time = 0;
    pir->last_edge_time = 0;

    pir->is_ready = 0;
    pir->presence_timeout_sent = 0;
}

/**
 * @brief  读取GPIO原始值
 */
static inline uint8_t PIR_ReadGPIO(PIR_Sensor_t* pir)
{
    return (HAL_GPIO_ReadPin(pir->gpio_port, pir->gpio_pin) == GPIO_PIN_SET) ? 1 : 0;
}

/**
 * @brief  处理PIR传感器（核心状态机）
 */
PIR_Event_t PIR_Process(PIR_Sensor_t* pir)
{
    uint32_t now = HAL_GetTick();
    PIR_Event_t event = PIR_EVENT_NONE;

    // 步骤1：检查预热状态
    if (!pir->is_ready)
    {
        if (now - pir->init_time >= PIR_PREHEAT_TIME)
        {
            pir->is_ready = 1; // 预热完成
        }
        return PIR_EVENT_NONE; // 预热期间忽略所有信号
    }

    // 步骤2：读取GPIO当前值
    pir->current_state = PIR_ReadGPIO(pir);

    // 步骤3：防抖处理
    if (pir->current_state != pir->last_state)
    {
        // 检测到电平变化，开始防抖
        pir->debounce_start = now;
        pir->last_state = pir->current_state;
        return PIR_EVENT_NONE;
    }

    // 步骤4：防抖时间到达，确认状态变化
    if (pir->current_state != pir->stable_state)
    {
        if (now - pir->debounce_start >= PIR_DEBOUNCE_TIME)
        {
            // 防抖完成，状态稳定
            uint8_t old_stable = pir->stable_state;
            pir->stable_state = pir->current_state;
            pir->last_edge_time = now;

            // 检测上升沿（0→1）
            if (old_stable == 0 && pir->stable_state == 1)
            {
                pir->motion_start_time = now;
                pir->presence_timeout_sent = 0;
                event = PIR_EVENT_MOTION_START;
            }
            // 检测下降沿（1→0）
            else if (old_stable == 1 && pir->stable_state == 0)
            {
                event = PIR_EVENT_MOTION_END;
            }
        }
    }

    // 步骤5：检测持续存在超时
    if (pir->stable_state == 1 && !pir->presence_timeout_sent)
    {
        if (now - pir->motion_start_time >= PIR_PRESENCE_TIMEOUT)
        {
            pir->presence_timeout_sent = 1;
            event = PIR_EVENT_PRESENCE_TIMEOUT;
        }
    }

    return event;
}

/**
 * @brief  检查传感器是否预热完成
 */
uint8_t PIR_IsReady(PIR_Sensor_t* pir)
{
    return pir->is_ready;
}

/**
 * @brief  获取当前是否检测到运动
 */
uint8_t PIR_IsMotionDetected(PIR_Sensor_t* pir)
{
    if (!pir->is_ready) return 0;
    return pir->stable_state;
}

/**
 * @brief  重置超时标志
 */
void PIR_ResetTimeout(PIR_Sensor_t* pir)
{
    pir->presence_timeout_sent = 0;
    pir->motion_start_time = HAL_GetTick();
}
