#include "gemini_buzzDriver.h"
extern Buzzer_HandleTypeDef myBuzzer;   //----------extern 的是main.c中定义的myBuzzer句柄变量
// 内部函数：设置物理电平
static void Buzzer_WritePin(Buzzer_HandleTypeDef* hbuzzer, uint8_t state) {
    // state: 1=响, 0=不响
    GPIO_PinState pinState;

    if (hbuzzer->ActiveLevel == BUZZER_ACTIVE_HIGH) {
        // 高电平触发：响=Set, 不响=Reset
        pinState = (state == 1) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    } else {
        // 低电平触发：响=Reset, 不响=Set
        pinState = (state == 1) ? GPIO_PIN_RESET : GPIO_PIN_SET;
    }
    
    HAL_GPIO_WritePin(hbuzzer->GPIOx, hbuzzer->GPIO_Pin, pinState);
}

// 初始化
void Buzzer_Init(Buzzer_HandleTypeDef* hbuzzer, GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, Buzzer_ActiveLevel_t ActiveLevel) {
    hbuzzer->GPIOx = GPIOx;
    hbuzzer->GPIO_Pin = GPIO_Pin;
    hbuzzer->ActiveLevel = ActiveLevel;
    
    hbuzzer->State = BUZZER_STATE_IDLE;
    hbuzzer->BeepCount = 0;
    
    // 初始化后默认关闭
    Buzzer_WritePin(hbuzzer, 0); 
}

// 简单响一声
void Buzzer_Beep(Buzzer_HandleTypeDef* hbuzzer, uint32_t duration_ms) {
    Buzzer_BeepPattern(hbuzzer, duration_ms, 0, 1);
}

// 复杂模式设定
void Buzzer_BeepPattern(Buzzer_HandleTypeDef* hbuzzer, uint32_t on_ms, uint32_t off_ms, uint16_t count) {
    hbuzzer->OnDuration = on_ms;
    hbuzzer->OffDuration = off_ms;
    hbuzzer->BeepCount = count;
    
    if (count > 0) {
        // 立即开始响第一次
        hbuzzer->State = BUZZER_STATE_ON;
        hbuzzer->StartTime = HAL_GetTick(); // 记录当前时间
        Buzzer_WritePin(hbuzzer, 1);        // 物理开启
    }
}

// 强制停止
void Buzzer_Stop(Buzzer_HandleTypeDef* hbuzzer) {
    hbuzzer->State = BUZZER_STATE_IDLE;
    hbuzzer->BeepCount = 0;
    Buzzer_WritePin(hbuzzer, 0);
}

// 核心状态机（放在 while(1) 里）
void Buzzer_Process(Buzzer_HandleTypeDef* hbuzzer)
{
    if (hbuzzer->State == BUZZER_STATE_IDLE) {
        return; // 空闲状态，啥也不做
    }

    // 获取当前时间
    uint32_t now = HAL_GetTick();

    switch (hbuzzer->State) {
        case BUZZER_STATE_ON:
            // 检查响的时间是否到了
            if (now - hbuzzer->StartTime >= hbuzzer->OnDuration) {
                // 时间到，关闭蜂鸣器
                Buzzer_WritePin(hbuzzer, 0);
                hbuzzer->BeepCount--; // 次数减1

                if (hbuzzer->BeepCount > 0) {
                    // 如果还有剩余次数，进入等待间隔状态
                    hbuzzer->State = BUZZER_STATE_OFF_WAIT;
                    hbuzzer->StartTime = now;
                } else {
                    // 没有次数了，回到空闲
                    hbuzzer->State = BUZZER_STATE_IDLE;
                }
            }
            break;

        case BUZZER_STATE_OFF_WAIT:
            // 检查间隔等待时间是否到了
            if (now - hbuzzer->StartTime >= hbuzzer->OffDuration) {
                // 时间到，再次开启蜂鸣器
                Buzzer_WritePin(hbuzzer, 1);
                hbuzzer->State = BUZZER_STATE_ON;
                hbuzzer->StartTime = now;
            }
            break;
            
        default:
            hbuzzer->State = BUZZER_STATE_IDLE;
            break;
    }
}


void buzz_proc(void)
{
	Buzzer_Process(&myBuzzer);
	
}
/********************************************使用示例*******************************************/
//									如何使用（高内聚低耦合的体现）
//假设你用 CubeMX 配置了 PB0 也是蜂鸣器引脚，默认高电平。

//在 main.c 中：

///* USER CODE BEGIN Includes */

///* USER CODE END Includes */

///* USER CODE BEGIN PV */
//// 1. 定义一个句柄变量（这就是对象）
//Buzzer_HandleTypeDef myBuzzer;
///* USER CODE END PV */

//int main(void) {
//    HAL_Init();
//    SystemClock_Config();
//    MX_GPIO_Init(); // CubeMX生成的初始化

//    // 2. 初始化你的蜂鸣器对象 (这一步实现了硬件解耦)
//    // 假设你的蜂鸣器接在 PB0，且是 高电平触发(Active High)
//    Buzzer_Init(&myBuzzer, GPIOB, GPIO_PIN_0, BUZZER_ACTIVE_HIGH);

//    // 场景A：开机响一声，长达 500ms
//    Buzzer_Beep(&myBuzzer, 500); 

//    while (1) {
//        // 3. 必须在循环里持续调用处理函数（它是非阻塞的，运行极快）
//        Buzzer_Process(&myBuzzer);

//        // --- 模拟业务逻辑 ---
//        
//        // 场景B：模拟按键按下，滴滴两声（响100ms, 停100ms, 重复2次）
//        if (Read_Key_Example() == PRESSED) {
//            Buzzer_BeepPattern(&myBuzzer, 100, 100, 2); 
//        }

//        // 场景C：严重报警，急促响5次
//        if (Error_Occured()) {
//            Buzzer_BeepPattern(&myBuzzer, 50, 50, 5);
//        }
//    }
//}

