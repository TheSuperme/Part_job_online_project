/**
 ******************************************************************************
 * @file    pir_sensor.c
 * @brief   HC-SR501人体红外传感器驱动实现
 ******************************************************************************
 */

#include "pir_sensor.h"

// 内部状态标志
static uint8_t last_stable[2] = {0, 0}; // 记录上次稳定值（用于边沿检测）

/**
 * @brief  初始化PIR传感器
 */
void PIR_Init(PIR_Sensor_t* pir, GPIO_TypeDef* port, uint16_t pin)
{
    pir->port = port;
    pir->pin = pin;

    pir->gpio_current = 0;
    pir->gpio_stable = 0;
    pir->is_motion = 0;

    pir->init_time = HAL_GetTick();
    pir->debounce_start = 0;
    pir->last_event_time = 0;
    pir->motion_start_time = 0;
    pir->cooldown_until = 0;
    pir->ignore_until = 0;

    pir->is_ready = 0;
    pir->debouncing = 0;
}

/**
 * @brief  读取GPIO原始值
 */
static inline uint8_t PIR_ReadGPIO(PIR_Sensor_t* pir)
{
    return (HAL_GPIO_ReadPin(pir->port, pir->pin) == GPIO_PIN_SET) ? 1 : 0;
}

/**
 * @brief  更新传感器状态
 */
void PIR_Update(PIR_Sensor_t* pir)
{
    uint32_t now = HAL_GetTick();

    // 步骤1：检查预热
    if (!pir->is_ready)
    {
        if (now - pir->init_time >= PIR_PREHEAT_TIME)
        {
            pir->is_ready = 1;
        }
        return;
    }

    // 步骤2：检查忽略期（蜂鸣器干扰屏蔽）
    if (now < pir->ignore_until)
    {
        pir->gpio_current = 0;
        pir->gpio_stable = 0;
        pir->is_motion = 0;
        return;
    }

    // 步骤3：读取GPIO当前值
    uint8_t gpio_raw = PIR_ReadGPIO(pir);

    // 步骤4：防抖处理
    if (gpio_raw != pir->gpio_current)
    {
        // GPIO值变化，开始防抖
        pir->gpio_current = gpio_raw;
        pir->debounce_start = now;
        pir->debouncing = 1;
        return;
    }

    // 步骤5：检查防抖时间是否到达
    if (pir->debouncing)
    {
        if (now - pir->debounce_start >= PIR_DEBOUNCE_TIME)
        {
            // 防抖完成，更新稳定值
            pir->gpio_stable = pir->gpio_current;
            pir->debouncing = 0;

            // 检查冷却期
            if (now < pir->cooldown_until)
            {
                return; // 冷却期内不更新运动状态
            }

            // 检查事件间隔
            if (now - pir->last_event_time < PIR_MIN_EVENT_INTERVAL)
            {
                return; // 事件间隔太短，忽略
            }

            // 更新运动状态
            if (pir->gpio_stable == 1 && pir->is_motion == 0)
            {
                // 上升沿：开始检测到运动
                pir->is_motion = 1;
                pir->motion_start_time = now;
                pir->last_event_time = now;
            }
            else if (pir->gpio_stable == 0 && pir->is_motion == 1)
            {
                // 下降沿：运动结束
                pir->is_motion = 0;
                pir->last_event_time = now;
            }
        }
    }
}

/**
 * @brief  检查是否检测到运动
 */
uint8_t PIR_IsMotionDetected(PIR_Sensor_t* pir)
{
    if (!pir->is_ready) return 0;
    return pir->is_motion;
}

/**
 * @brief  检查是否刚检测到人来（上升沿，带去重）
 */
uint8_t PIR_JustDetected(PIR_Sensor_t* pir)
{
    if (!pir->is_ready) return 0;

    static PIR_Sensor_t* last_pir = NULL;
    static uint8_t last_idx = 0;

    // 简单的多实例支持（最多2个传感器）
    uint8_t idx = (pir->port == GPIOB && pir->pin == GPIO_PIN_0) ? 0 : 1;

    if (pir->is_motion == 1 && last_stable[idx] == 0)
    {
        last_stable[idx] = 1;
        return 1; // 上升沿
    }

    if (pir->is_motion == 0)
    {
        last_stable[idx] = 0;
    }

    return 0;
}

/**
 * @brief  检查是否刚检测到人走（下降沿，带去重）
 */
uint8_t PIR_JustLeft(PIR_Sensor_t* pir)
{
    if (!pir->is_ready) return 0;

    static uint8_t last_motion[2] = {0, 0};
    uint8_t idx = (pir->port == GPIOB && pir->pin == GPIO_PIN_0) ? 0 : 1;

    if (pir->is_motion == 0 && last_motion[idx] == 1)
    {
        last_motion[idx] = 0;
        return 1; // 下降沿
    }

    if (pir->is_motion == 1)
    {
        last_motion[idx] = 1;
    }

    return 0;
}

/**
 * @brief  检查是否超时
 */
uint8_t PIR_IsTimeout(PIR_Sensor_t* pir)
{
    if (!pir->is_ready || !pir->is_motion) return 0;

    uint32_t now = HAL_GetTick();
    return (now - pir->motion_start_time >= PIR_PRESENCE_TIMEOUT) ? 1 : 0;
}

/**
 * @brief  检查传感器是否预热完成
 */
uint8_t PIR_IsReady(PIR_Sensor_t* pir)
{
    return pir->is_ready;
}

/**
 * @brief  设置忽略时间（蜂鸣器干扰屏蔽）
 */
void PIR_SetIgnore(PIR_Sensor_t* pir, uint32_t duration_ms)
{
    pir->ignore_until = HAL_GetTick() + duration_ms;
}

/**
 * @brief  重置传感器
 */
void PIR_Reset(PIR_Sensor_t* pir)
{
    pir->gpio_current = 0;
    pir->gpio_stable = 0;
    pir->is_motion = 0;
    pir->debouncing = 0;
    pir->cooldown_until = HAL_GetTick() + PIR_COOLDOWN_TIME;
}
