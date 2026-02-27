#ifndef __28BYJ48_APP_H__
#define __28BYJ48_APP_H__

#include "bsp_system.h"
#include "main.h"

/* ============================================================
 *  使用说明（非阻塞版本）
 * ============================================================
 * 1. 在CubeMX中配置：
 *    - 4个GPIO引脚：IN1, IN2, IN3, IN4（推挽输出）
 *    - TIM2定时器：内部时钟，预分频71，自动重装载999，使能中断
 *
 * 2. 在main.c中调用初始化：
 *    StepMotor_Init(&htim2);
 *
 * 3. 启动电机（非阻塞）：
 *    StepMotor_RotateAngle(90.0f, SPEED_FAST, STEP_MOTOR_DIR_FORWARD);
 *
 * 4. 查询状态：
 *    if (StepMotor_IsBusy()) {
 *        // 电机正在运行
 *    } else {
 *        // 电机已停止，可以发送新指令
 *    }
 *
 * 5. 紧急停止：
 *    StepMotor_Stop();
 */

/*
硬件连接：
28BYJ48         MCU
IN1     ->      PB6
IN2     ->      PB7
IN3     ->      PB10
IN4     ->      PB11
5V      ->      5V
GND     ->      GND
*/

/* ============================================================
 *  枚举类型定义
 * ============================================================ */

/**
 * @brief 步进电机旋转方向枚举
 */
typedef enum {
    STEP_MOTOR_DIR_FORWARD  = 0,  // 正转
    STEP_MOTOR_DIR_BACKWARD = 1   // 反转
} StepMotor_DirectionTypeDef;

/**
 * @brief 步进电机速度等级枚举
 *
 * 枚举值为每步之间的延时（单位：毫秒），同时作为定时器周期配置的依据。
 *
 * 注意：28BYJ-48 线圈电感较大，步进间隔低于 2ms 时线圈来不及建立足够的磁场，
 *       转子会失步（原地震动而不旋转）。因此最快可靠速度为 2ms/步。
 *
 * SPEED_FAST   : 2ms/步，最快可靠速度（转一圈约 8 秒）
 * SPEED_NORMAL : 5ms/步，正常速度（转一圈约 20 秒）
 * SPEED_SLOW   : 8ms/步，慢速（转一圈约 33 秒）
 * SPEED_CRAWL  : 15ms/步，极慢，适合需要大扭矩的场合（转一圈约 61 秒）
 */
typedef enum {
    SPEED_FAST   = 2,   // 对应定时器周期 2ms，最快可靠速度
    SPEED_NORMAL = 5,   // 对应定时器周期 5ms
    SPEED_SLOW   = 8,   // 对应定时器周期 8ms
    SPEED_CRAWL  = 15   // 对应定时器周期 15ms，最大扭矩
} StepMotor_SpeedTypeDef;

/* ============================================================
 *  公共接口函数声明
 * ============================================================ */

/**
 * @brief  步进电机初始化
 * @param  htim  定时器句柄指针（推荐使用 TIM2）
 * @note   必须在使用其他函数前调用，传入已配置好的定时器
 */
void StepMotor_Init(TIM_HandleTypeDef *htim);

/**
 * @brief  控制电机旋转指定步数（非阻塞）
 * @param  speed      速度等级，取 StepMotor_SpeedTypeDef 枚举值
 * @param  direction  旋转方向，取 StepMotor_DirectionTypeDef 枚举值
 * @param  step_count 需要运行的步数
 * @retval true=成功启动, false=电机忙（上次任务未完成）
 */
uint8_t StepMotor_SetSpeed(StepMotor_SpeedTypeDef speed,
                           StepMotor_DirectionTypeDef direction,
                           uint32_t step_count);

/**
 * @brief  控制电机旋转指定角度（非阻塞）
 * @param  angle_deg  目标旋转角度，单位：度，支持小数
 * @param  speed      速度等级，取 StepMotor_SpeedTypeDef 枚举值
 * @param  direction  旋转方向，取 StepMotor_DirectionTypeDef 枚举值
 * @retval true=成功启动, false=电机忙（上次任务未完成）
 */
uint8_t StepMotor_RotateAngle(float angle_deg,
                              StepMotor_SpeedTypeDef speed,
                              StepMotor_DirectionTypeDef direction);

/**
 * @brief  控制电机旋转指定圈数（非阻塞）
 * @param  circles    目标旋转圈数，正整数
 * @param  speed      速度等级，取 StepMotor_SpeedTypeDef 枚举值
 * @param  direction  旋转方向，取 StepMotor_DirectionTypeDef 枚举值
 * @retval true=成功启动, false=电机忙（上次任务未完成）
 */
uint8_t StepMotor_RotateCircle(uint32_t circles,
                               StepMotor_SpeedTypeDef speed,
                               StepMotor_DirectionTypeDef direction);

/**
 * @brief  查询电机是否正在运行
 * @retval true=运行中, false=空闲
 */
uint8_t StepMotor_IsBusy(void);

/**
 * @brief  获取剩余步数
 * @retval 剩余未完成的步数
 */
uint32_t StepMotor_GetRemainingSteps(void);

/**
 * @brief  立即停止电机并关闭所有线圈（紧急停止）
 * @note   调用后电机会失去保持力矩，可能会有惯性滑动
 */
void StepMotor_Stop(void);

/**
 * @brief  定时器中断回调函数（内部使用，用户无需调用）
 * @note   在 stm32f1xx_it.c 的 TIM2_IRQHandler 中会自动调用 HAL_TIM_IRQHandler
 *         然后触发此回调
 */
void StepMotor_TIM_Callback(TIM_HandleTypeDef *htim);
void v_open_door(void);		//开门
void v_close_door(void);		//关门

#endif /* __28BYJ48_APP_H__ */
