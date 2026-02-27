#include "ir_remote.h"
#include "tim.h"

uint8_t is_people_door;  	//门外是否有人   0--没有   1---有
uint8_t is_people_window;  	//窗外是否有人   0--没有   1---有


volatile uint8_t ir_data_ready = 0;
volatile uint8_t ir_key_code   = 0;

/* 内部变量 */
static volatile uint32_t last_capture = 0; // 上次捕获值
static volatile uint8_t  ir_state = 0;     // 0=等待引导码, 1=接收数据
static volatile uint8_t  ir_bit_cnt = 0;   // 已接收的位数
static volatile uint32_t ir_temp_data = 0; // 临时存放32位数据


// 启动红外接收 (放在 main 函数初始化里)
void IR_Init(void)
{
    // 启动 TIM1 通道 1 的输入捕获中断
    HAL_TIM_IC_Start_IT(&htim1, TIM_CHANNEL_1);
}


/**
 * @brief 定时器输入捕获回调处理
 */
void IR_TIM_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM1) return;

    // 1. 读取当前捕获值
    uint32_t current = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    
    // 2. 计算两次下降沿之间的时间差 (考虑16位溢出)
    uint32_t duration = (current >= last_capture) ? 
                        (current - last_capture) : 
                        (0xFFFF - last_capture + current + 1);
    last_capture = current;

    // 3. 检测引导码 (13.5ms = 13500us，允许误差)
    if (duration > 13000 && duration < 14000)
    {
        ir_state = 1;      // 进入数据接收状态
        ir_bit_cnt = 0;    // 清零位计数
        ir_temp_data = 0;  // 清空数据缓冲
        return;
    }

    // 4. 接收 32 位数据
    if (ir_state == 1)
    {
        // 判定逻辑 1 (约 2250us)
        if (duration > 2000 && duration < 2500)
        {
            ir_temp_data |= (1UL << ir_bit_cnt); // NEC协议低位在前
            ir_bit_cnt++;
        }
        // 判定逻辑 0 (约 1120us)
        else if (duration > 800 && duration < 1500)
        {
            // 数据位默认为0，不需要显式赋值，直接计数加1即可
            ir_bit_cnt++;
        }
        else
        {
            // 收到异常时序（比如干扰），重置状态机
            ir_state = 0; 
        }

        // 5. 32位数据全部接收完毕
        if (ir_bit_cnt >= 32)
        {
            uint8_t cmd     = (ir_temp_data >> 16) & 0xFF;
            uint8_t cmd_inv = (ir_temp_data >> 24) & 0xFF;

            /* 校验：命令码 + 命令反码 应等于 0xFF */
            if ((cmd + cmd_inv) == 0xFF)
            {
                ir_key_code   = cmd;
                ir_data_ready = 1;
            }

            ir_state = 0; // 一帧接收完毕，等待下一个引导码
        }
    }
}

// 我们在这里重写 HAL 库的回调函数，将中断事件转交给我们的红外驱动
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    IR_TIM_CaptureCallback(htim);
}
/**
 * @brief  获取按键值，获取后自动清除标志
 * @return 按键码，无数据返回0xFF
 */
uint8_t IR_GetKey(void)
{
    if (ir_data_ready)
    {
        ir_data_ready = 0;
        return ir_key_code;
    }
    return 0xFF;
}


void v_ic_proc(void)
{
	// 检查是否有新的红外遥控按键按下
	uint8_t key_code = 0; // 存放红外键码
	key_code = IR_GetKey();

//	if (key_code != 0xFF) 
//	{
//		my_printf(&huart1,"Key Code: %02X", key_code);

//	}
	if(key_code == IR_KEY_OK)				//【OK】键
	{
		system_mode = 1- system_mode;
	}else if(key_code == IR_KEY_LEFT)		//【左】键
	{
		 v_open_door();		//开门	
	}else if(key_code == IR_KEY_RIGHT)		//【右】键
	{
		 v_close_door();	//关门
	}else if(key_code == IR_KEY_UP)			//【上】键
	{
		 v_open_window();	//开窗	
	}else if(key_code == IR_KEY_DOWN)		//【下】键
	{
		 v_close_window();	//关窗	
	}
	
	
}
			