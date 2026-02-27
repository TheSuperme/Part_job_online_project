#include "app_oled.h"

uint16_t buffer[128]; 					// 这个保留，画线要用
uint32_t count = 0;
uint8_t oled_disp_mode = 0;				//0---显示文本模式    1--显示曲线
 

void OLED_Proc(void)
{
    count++; 
    if(count > 8888) count = 0;
    
    // 清除显存
    OLED_operate_gram(PEN_CLEAR);
    
    if(oled_disp_mode == 0)
    {
//        // 修改：显示一些简单的固定内容测试屏幕
//        LcdSprintf(COLUMN0, LINE0, "Test Count:%d", count);
//		LcdSprintf(COLUMN0, LINE0, "mode = %d",system_mode);
//        LcdSprintf(COLUMN0, LINE1, "Door_STA: %d",door_status);
//        LcdSprintf(COLUMN0, LINE2, "Window_STA: %d",window_status);
//		// 3. 黄金调试位：实时显示状态机的进度
//        // 0=没看到人, 1=看到人了正在倒计时等刷卡, 2=刷卡成功开门了正在等关门
//        LcdSprintf(COLUMN0, LINE3, "D_Logic : %d", door_state);
//        LcdSprintf(COLUMN0, LINE4, "W_Logic : %d", window_state);
//		
		// 1. 显示当前系统模式
        if(system_mode == 0) {
            LcdSprintf(COLUMN0, LINE0, "Mode: AUTO  ");
        } else {
            LcdSprintf(COLUMN0, LINE0, "Mode: MANUAL");
        }
        
        // 2. 显示物理电平状态 (0或1)
        uint8_t raw_door = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);
        uint8_t raw_win = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1);
        LcdSprintf(COLUMN0, LINE1, "Pin D:%d W:%d", raw_door, raw_win);
        
        // 3. 显示状态机的进度
        LcdSprintf(COLUMN0, LINE2, "Logic D:%d W:%d", door_state, window_state);
        
		
		LcdSprintf(COLUMN0, LINE3, "STA: D:%d W:%d",door_status,window_status);
		
		
        // 4. ? 核心调试显示：红外预热倒计时 ?
        if(hcsr501_ready == 0)
        {

 
        }
        else
        {
            LcdSprintf(COLUMN0, LINE4, "Sensor READY! ");
        }
    }
    else
    {
        // 如果你要测试画线，需要给 buffer 赋值
        // 这里先随便画一条线测试
        for(int i=0; i<128; i++) buffer[i] = i % 64; 
        OLED_Draw_Line(buffer);
    }
    
    // 刷新屏幕 (通过DMA发送)
    OLED_refresh_gram();
}

