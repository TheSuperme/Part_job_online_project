#ifndef __BSP_SYSTEM_H__
#define __BSP_SYSTEM_H__

#include "stdio.h"
#include "stdarg.h"
#include "string.h"
#include <stdint.h>
#include <stdlib.h>


#include "main.h"
#include "usart.h"
#include "uart_app.h"
#include "ringbuffer.h"
#include "key_app.h"
#include "schedule.h"
#include "gemini_buzzDriver.h"
#include "HW_app_v2.h"
#include "app_oled.h"
#include "OLED.h" 
#include "28byj48_app.h"
#include "servo_app.h"
#include "ir_remote.h"


extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern uint16_t uart_rx_index;//接收缓存索引
extern uint32_t uart_rx_ticks;//接收缓存时间戳
extern uint8_t uart_rx_buffer[128];//接收缓存
extern uint8_t uart_rx_dma_buffer[128];//接收缓存

extern uint8_t door_status;			//门的状态   0---关门     1--开门
extern uint8_t window_status;			//窗的状态   0---关窗     1--开窗



#endif

