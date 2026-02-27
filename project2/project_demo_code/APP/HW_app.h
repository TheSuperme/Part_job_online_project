/**
 ******************************************************************************
 * @file    HW_app.h
 * @brief   人体红外传感器应用层（基于hcsr501驱动库）
 ******************************************************************************
 */

#ifndef __HW_APP_H
#define __HW_APP_H

#include "bsp_system.h"
#include "main.h"
#include "hcsr501.h"

/* ================== 全局变量声明 ================== */
extern uint8_t system_mode;        // 0:自动模式, 1:手动模式
extern uint8_t rfid_door_valid;    // 门刷卡有效标志（1有效，0无效）
extern uint8_t rfid_window_valid;  // 窗刷卡有效标志（1有效，0无效）
extern uint8_t door_state;         // 门状态机
extern uint8_t window_state;       // 窗状态机
extern uint8_t hcsr501_ready;      // 传感器预热完成标志位

/* ================== 函数声明 ================== */
void v_BodyHw_init(void);          // 初始化
void v_hw_body_read(void);         // 状态机处理（需在主循环调用）

/* 外部函数（舵机和步进电机控制） */
extern void v_open_door(void);
extern void v_close_door(void);
extern void v_open_window(void);
extern void v_close_window(void);

#endif /* __HW_APP_H */
