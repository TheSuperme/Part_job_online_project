#ifndef __UART_APP_H__
#define __UART_APP_H__

#include "bsp_system.h"
void v_usart_startWorkInit(void);//使用串口前请在main.c中初始化该函数，不然无法接收
void uart_proc(void);
int my_printf(UART_HandleTypeDef *huart, const char *format, ...);
#endif

