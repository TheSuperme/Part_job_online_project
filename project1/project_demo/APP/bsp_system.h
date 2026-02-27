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


extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern uint16_t uart_rx_index;//接收缓存索引
extern uint32_t uart_rx_ticks;//接收缓存时间戳
extern uint8_t uart_rx_buffer[128];//接收缓存
extern uint8_t uart_rx_dma_buffer[128];//接收缓存


#endif

