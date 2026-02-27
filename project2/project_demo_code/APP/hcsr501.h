/**
 ******************************************************************************
 * @file    hcsr501.h
 * @brief   HC-SR501 人体红外传感器驱动库（事件驱动版）
 * @author  重构版本
 * @date    2026
 ******************************************************************************
 * @attention
 *
 * HC-SR501 特性：
 * - 预热时间：30-60秒
 * - 延迟时间：0.3-5分钟（可调）
 * - 触发方式：单次/重复（跳线选择）
 * - 延迟复位：检测结束后2-3秒才变为低电平（硬件特性）
 *
 * 本驱动库特点：
 * - 事件驱动：检测上升沿（人来）和下降沿（人走）
 * - 自动预热：启动后60秒内忽略所有信号
 * - 软件防抖：5ms防抖时间
 * - 存在检测：支持持续存在超时检测
 * - 多实例：支持多个传感器独立工作
 ******************************************************************************
 */

#ifndef __HCSR501_H
#define __HCSR501_H

#include "main.h"

/* ==================== 配置参数 ==================== */
#define PIR_PREHEAT_TIME      60000   // 预热时间60秒
#define PIR_DEBOUNCE_TIME     5       // 防抖时间5ms
#define PIR_PRESENCE_TIMEOUT  15000   // 持续存在超时15秒

/* ==================== 事件类型 ==================== */
typedef enum {
    PIR_EVENT_NONE = 0,              // 无事件
    PIR_EVENT_MOTION_START,          // 检测到运动开始（上升沿）
    PIR_EVENT_MOTION_END,            // 运动结束（下降沿）
    PIR_EVENT_PRESENCE_TIMEOUT       // 持续存在超时
} PIR_Event_t;

/* ==================== 传感器对象 ==================== */
typedef struct {
    // 硬件配置
    GPIO_TypeDef* gpio_port;         // GPIO端口
    uint16_t gpio_pin;               // GPIO引脚

    // 状态变量
    uint8_t current_state;           // 当前GPIO状态（0/1）
    uint8_t last_state;              // 上次GPIO状态
    uint8_t stable_state;            // 稳定状态（防抖后）

    // 时间戳
    uint32_t init_time;              // 初始化时间
    uint32_t debounce_start;         // 防抖开始时间
    uint32_t motion_start_time;      // 运动开始时间
    uint32_t last_edge_time;         // 最后边沿时间

    // 标志位
    uint8_t is_ready;                // 预热完成标志
    uint8_t presence_timeout_sent;   // 超时事件已发送标志

} PIR_Sensor_t;

/* ==================== API 函数 ==================== */

/**
 * @brief  初始化PIR传感器
 * @param  pir: 传感器对象指针
 * @param  port: GPIO端口（如GPIOB）
 * @param  pin: GPIO引脚（如GPIO_PIN_0）
 * @retval None
 */
void PIR_Init(PIR_Sensor_t* pir, GPIO_TypeDef* port, uint16_t pin);

/**
 * @brief  处理PIR传感器（需在主循环或定时器中调用）
 * @param  pir: 传感器对象指针
 * @retval PIR_Event_t: 检测到的事件
 *
 * @note   返回值说明：
 *         - PIR_EVENT_MOTION_START: 检测到人来（上升沿）
 *         - PIR_EVENT_MOTION_END: 检测到人走（下降沿）
 *         - PIR_EVENT_PRESENCE_TIMEOUT: 人持续存在超过15秒
 *         - PIR_EVENT_NONE: 无事件
 */
PIR_Event_t PIR_Process(PIR_Sensor_t* pir);

/**
 * @brief  检查传感器是否预热完成
 * @param  pir: 传感器对象指针
 * @retval 1=已预热, 0=预热中
 */
uint8_t PIR_IsReady(PIR_Sensor_t* pir);

/**
 * @brief  获取当前是否检测到运动
 * @param  pir: 传感器对象指针
 * @retval 1=有运动, 0=无运动
 */
uint8_t PIR_IsMotionDetected(PIR_Sensor_t* pir);

/**
 * @brief  重置超时标志（用于重新开始计时）
 * @param  pir: 传感器对象指针
 * @retval None
 */
void PIR_ResetTimeout(PIR_Sensor_t* pir);

#endif /* __HCSR501_H */
