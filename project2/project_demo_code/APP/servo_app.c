#include "servo_app.h"
#include "tim.h"

/**
 * @brief  初始化并启动舵机 PWM 输出
 * @note   操作 TIM3 的 Channel 1 (引脚 PA6)
 * @retval None
 */
void v_pwmOutFor_Servo_Init(void)
{
    /* 启动 TIM3 PWM 输出：通道 1 */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

/**
 * @brief  设置 SG90 舵机的目标角度
 * @param  Angle: 目标角度，范围 0.0 ~ 180.0
 * @note   SG90 控制原理 (50Hz, 周期 20ms = 20000us):
 * 0度   对应脉宽 0.5ms (500us)
 * 90度  对应脉宽 1.5ms (1500us)
 * 180度 对应脉宽 2.5ms (2500us)
 * 前提：CubeMX 中必须设置 PSC = 71, ARR = 19999 (即 1us 计一次数)
 * @retval None
 */
void servo_set_angle(float Angle)
{
    // 1. 安全保护：限制输入角度在 0 到 180 度之间
    if (Angle < 0.0f)   Angle = 0.0f;
    if (Angle > 180.0f) Angle = 180.0f;

    // 2. 数学映射计算：将角度转换为对应的微秒数 (CCR值)
    // 换算公式: 脉宽 = (角度 / 180度) * 2000us + 500us基础偏移
    uint16_t pulse_width = (uint16_t)((Angle / 180.0f) * 2000.0f + 500.0f);

    // 3. 高效更新寄存器：直接修改 TIM3 通道1 的捕获/比较寄存器
    TIM3->CCR1 = pulse_width; 
}

uint8_t window_status;			//窗的状态   0---关窗     1--开窗
void v_open_window(void)			//开窗
{
	servo_set_angle(90);
	window_status = 1;
}

void v_close_window(void)			//关窗
{
	servo_set_angle(0);
	window_status =0;
}
