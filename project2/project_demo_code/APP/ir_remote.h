#ifndef IR_REMOTE_H
#define IR_REMOTE_H

#include "bsp_system.h"
#include "main.h"

/* 遥控器按键键码（根据你的遥控器实际值修改） */
#define IR_KEY_OK       0x1C  			//【OK】键
#define IR_KEY_LEFT     0x08  			//【左】键
#define IR_KEY_RIGHT    0x5A  			//【右】键
#define IR_KEY_UP       0x18  			//【上】键
#define IR_KEY_DOWN     0x52  			//【下】键

void IR_Init(void);// 启动红外接收 (放在 main 函数初始化里)
void IR_TIM_CaptureCallback(TIM_HandleTypeDef *htim);
uint8_t IR_GetKey(void);
void v_ic_proc(void);
#endif

