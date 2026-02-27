#ifndef __SERVO_APP_H
#define __SERVO_APP_H

#include "bsp_system.h"
#include "main.h"

void v_pwmOutFor_Servo_Init(void);
void servo_set_angle(float Angle);
void v_open_window(void);			//¿ª´°
void v_close_window(void);			//¹Ø´°
#endif

