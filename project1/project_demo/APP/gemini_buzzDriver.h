#ifndef __GEMIN_BUZZDRIVER_H__
#define __GEMIN_BUZZDRIVER_H__

#include "bsp_system.h"

// 定义蜂鸣器的触发电平
typedef enum {
    BUZZER_ACTIVE_LOW  = 0, // 低电平触发（响）
    BUZZER_ACTIVE_HIGH = 1  // 高电平触发（响）
} Buzzer_ActiveLevel_t;

// 蜂鸣器的工作状态（内部使用）
typedef enum {
    BUZZER_STATE_IDLE = 0, // 空闲
    BUZZER_STATE_ON,       // 正在响
    BUZZER_STATE_OFF_WAIT  // 响完了，正在等待间隔（用于连续鸣叫）
} Buzzer_State_t;

// 蜂鸣器句柄对象（核心结构体）
typedef struct {
    // --- 硬件配置 (初始化时设置) ---
    GPIO_TypeDef* GPIOx;       // GPIO端口，如 GPIOA
    uint16_t             GPIO_Pin;    // GPIO引脚，如 GPIO_PIN_5
    Buzzer_ActiveLevel_t ActiveLevel; // 有效电平

    // --- 运行时状态 (用户无需手动修改) ---
    Buzzer_State_t State;       // 当前状态
    uint32_t       StartTime;   // 状态开始的时间戳
    uint32_t       OnDuration;  // 响持续时间 (ms)
    uint32_t       OffDuration; // 停顿持续时间 (ms)
    uint16_t       BeepCount;   // 剩余鸣叫次数
} Buzzer_HandleTypeDef;

// --- 函数接口 ---

// 初始化（绑定GPIO）
void Buzzer_Init(Buzzer_HandleTypeDef* hbuzzer, GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, Buzzer_ActiveLevel_t ActiveLevel);
// 核心处理函数（需在主循环 while(1) 中不断调用）
void Buzzer_Process(Buzzer_HandleTypeDef* hbuzzer);
// 功能1：简单响一声 (非阻塞)
void Buzzer_Beep(Buzzer_HandleTypeDef* hbuzzer, uint32_t duration_ms);
// 功能2：复杂模式 (响on_ms，停off_ms，循环count次)
void Buzzer_BeepPattern(Buzzer_HandleTypeDef* hbuzzer, uint32_t on_ms, uint32_t off_ms, uint16_t count);
// 功能3：强制停止
void Buzzer_Stop(Buzzer_HandleTypeDef* hbuzzer);

void buzz_proc(void);
#endif

