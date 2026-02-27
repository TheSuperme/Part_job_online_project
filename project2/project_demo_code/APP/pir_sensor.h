/**
 ******************************************************************************
 * @file    pir_sensor.h
 * @brief   HC-SR501人体红外传感器驱动（增强防抖版）
 * @version 2.0
 * @date    2026
 ******************************************************************************
 * @attention
 *
 * 本驱动特点：
 * 1. 双重防抖：硬件防抖(50ms) + 事件间隔防抖(1秒)
 * 2. 蜂鸣器干扰屏蔽：蜂鸣器响后2秒内忽略传感器信号
 * 3. 状态冷却期：状态转换后3秒内不接受新触发
 * 4. 完全独立：不依赖原有代码，可直接使用
 *
 ******************************************************************************
 */

#ifndef __PIR_SENSOR_H
#define __PIR_SENSOR_H

#include "main.h"

/* ==================== 配置参数 ==================== */
#define PIR_PREHEAT_TIME        60000   // 预热时间60秒（可改为30000测试）
#define PIR_DEBOUNCE_TIME       50      // 信号稳定时间50ms（防止毛刺）
#define PIR_MIN_EVENT_INTERVAL  1000    // 两次事件最小间隔1秒
#define PIR_COOLDOWN_TIME       3000    // 状态冷却期3秒
#define PIR_PRESENCE_TIMEOUT    15000   // 持续在场超时15秒

/* ==================== 传感器对象 ==================== */
typedef struct {
    // GPIO配置
    GPIO_TypeDef* port;
    uint16_t pin;

    // 状态
    uint8_t gpio_current;        // 当前GPIO值
    uint8_t gpio_stable;         // 稳定后的值
    uint8_t is_motion;           // 是否检测到运动（对外接口）

    // 时间戳
    uint32_t init_time;          // 初始化时间
    uint32_t debounce_start;     // 防抖开始时间
    uint32_t last_event_time;    // 上次事件时间
    uint32_t motion_start_time;  // 运动开始时间
    uint32_t cooldown_until;     // 冷却期结束时间
    uint32_t ignore_until;       // 忽略信号直到此时间（用于屏蔽蜂鸣器干扰）

    // 标志
    uint8_t is_ready;            // 预热完成
    uint8_t debouncing;          // 正在防抖

} PIR_Sensor_t;

/* ==================== API 函数 ==================== */

/**
 * @brief  初始化PIR传感器
 * @param  pir: 传感器对象
 * @param  port: GPIO端口
 * @param  pin: GPIO引脚
 */
void PIR_Init(PIR_Sensor_t* pir, GPIO_TypeDef* port, uint16_t pin);

/**
 * @brief  更新传感器状态（主循环调用）
 * @param  pir: 传感器对象
 * @note   此函数只负责读取和防抖，不产生事件
 */
void PIR_Update(PIR_Sensor_t* pir);

/**
 * @brief  检查是否检测到运动（稳定后的结果）
 * @param  pir: 传感器对象
 * @retval 1=有运动, 0=无运动
 */
uint8_t PIR_IsMotionDetected(PIR_Sensor_t* pir);

/**
 * @brief  检查是否刚检测到人来（上升沿）
 * @param  pir: 传感器对象
 * @retval 1=刚检测到, 0=无
 * @note   此函数有"去重"功能，同一次运动只返回一次1
 */
uint8_t PIR_JustDetected(PIR_Sensor_t* pir);

/**
 * @brief  检查是否刚检测到人走（下降沿）
 * @param  pir: 传感器对象
 * @retval 1=刚离开, 0=无
 * @note   此函数有"去重"功能，同一次离开只返回一次1
 */
uint8_t PIR_JustLeft(PIR_Sensor_t* pir);

/**
 * @brief  检查是否超时（人持续在场超过15秒）
 * @param  pir: 传感器对象
 * @retval 1=超时, 0=未超时
 */
uint8_t PIR_IsTimeout(PIR_Sensor_t* pir);

/**
 * @brief  检查传感器是否预热完成
 * @param  pir: 传感器对象
 * @retval 1=已预热, 0=预热中
 */
uint8_t PIR_IsReady(PIR_Sensor_t* pir);

/**
 * @brief  设置忽略时间（用于屏蔽蜂鸣器干扰）
 * @param  pir: 传感器对象
 * @param  duration_ms: 忽略时长（毫秒）
 * @note   调用后，传感器在指定时间内不响应任何信号
 */
void PIR_SetIgnore(PIR_Sensor_t* pir, uint32_t duration_ms);

/**
 * @brief  重置传感器（清除所有状态）
 * @param  pir: 传感器对象
 */
void PIR_Reset(PIR_Sensor_t* pir);

#endif /* __PIR_SENSOR_H */
