/**
 ******************************************************************************
 * @file    HW_app_v2.h
 * @brief   人体红外传感器应用层V2（基于pir_sensor驱动）
 * @version 2.0 - 全新版本，解决蜂鸣器干扰问题
 ******************************************************************************
 */

#ifndef __HW_APP_V2_H
#define __HW_APP_V2_H

#include "bsp_system.h"
#include "main.h"
#include "pir_sensor.h"
//#include "stm32f10x.h"                  // Device header
/* ================== 全局变量声明 ================== */
extern uint8_t system_mode;        // 0:自动模式, 1:手动模式
extern uint8_t rfid_door_valid;    // 门刷卡有效标志
extern uint8_t rfid_window_valid;  // 窗刷卡有效标志
extern uint8_t door_state;         // 门状态机
extern uint8_t window_state;       // 窗状态机
extern uint8_t hcsr501_ready;      // 传感器预热完成标志

/* ================== 函数声明 ================== */

/**
 * @brief  初始化人体红外传感器
 * @note   在main.c的初始化部分调用一次
 */
void HW_Init_V2(void);

/**
 * @brief  人体红外传感器主处理函数
 * @note   在主循环中调用（通过scheduler）
 */
void HW_Process_V2(void);

/* 外部函数（舵机和步进电机控制） */
extern void v_open_door(void);
extern void v_close_door(void);
extern void v_open_window(void);
extern void v_close_window(void);

#endif /* __HW_APP_V2_H */
