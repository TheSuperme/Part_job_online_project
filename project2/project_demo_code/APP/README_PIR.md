# HC-SR501 人体红外传感器驱动库使用说明

## 📁 文件列表

新创建的文件：
- `hcsr501.h` - 传感器驱动库头文件
- `hcsr501.c` - 传感器驱动库实现
- `HW_app.h` - 应用层头文件（已重写）
- `HW_app.c` - 应用层实现（已重写）

## 🔧 集成步骤

### 步骤1：添加文件到项目

在Keil MDK中：
1. 右键 `APP` 组 → `Add Existing Files to Group 'APP'`
2. 选择并添加：
   - `hcsr501.c`
   - `HW_app.c`（已存在，覆盖即可）

### 步骤2：确认头文件包含

在 `bsp_system.h` 中，确保包含了 `HW_app.h`（应该已经包含）：
```c
#include "HW_app.h"
```

### 步骤3：main.c 无需修改

你的 `main.c` 中已经有以下代码，无需修改：
```c
// 在初始化部分
v_BodyHw_init();  // 初始化人体红外传感器

// 在主循环中（通过scheduler调用）
scheduler_run();  // 调度器会调用 v_hw_body_read()
```

### 步骤4：编译烧录

1. 编译项目（Build）
2. 烧录到STM32
3. 观察OLED显示的状态

---

## 🎯 核心改进

### 1. 事件驱动架构

**旧版本问题**：
```c
// 旧代码：持续检查状态，容易陷入循环
if (PIR == 1) {
    door_timer = HAL_GetTick(); // 一直重置timer
}
```

**新版本解决方案**：
```c
// 新代码：检测边沿事件
PIR_EVENT_MOTION_START   // 人来了（上升沿 0→1）
PIR_EVENT_MOTION_END     // 人走了（下降沿 1→0）
PIR_EVENT_PRESENCE_TIMEOUT // 人持续存在15秒
```

### 2. 状态机逻辑

```
State 0 (空闲)
    ↓ PIR_EVENT_MOTION_START（检测到人来）
State 1 (等待刷卡)
    ↓ RFID刷卡成功
State 2 (等待人离开)
    ↓ PIR_EVENT_MOTION_END（检测到人走）→ 等待5秒
State 0 (关门，回到空闲)

安全机制：
State 2 → 15秒超时 → PIR_EVENT_PRESENCE_TIMEOUT → 强制关门
```

### 3. 关键特性

| 特性 | 说明 |
|------|------|
| **自动预热** | 启动后60秒内忽略所有信号 |
| **边沿检测** | 准确检测人来（上升沿）和人走（下降沿） |
| **软件防抖** | 5ms防抖，过滤干扰信号 |
| **超时保护** | 15秒后强制关门，防止门一直开着 |
| **多实例支持** | 门和窗独立工作，互不干扰 |

---

## 🐛 调试模式

### 启用调试输出

修改 `HW_app.c` 第24行：
```c
// 将这行：
// #define DEBUG_PIR_SENSOR

// 改为：
#define DEBUG_PIR_SENSOR
```

### 调试输出示例

编译烧录后，串口会显示：
```
[DOOR] State 0->1: Motion detected        // 检测到人来
[DOOR] State 1->2: RFID valid, opening    // 刷卡成功，开门
[DOOR] State 2: Motion ended, wait 5s     // 人离开，等待5秒
[DOOR] State 2->0: 5s passed, closing     // 关门

Door: state=0, motion=0, ready=1          // 每秒状态输出
Window: state=0, motion=0, ready=1
```

---

## 📊 API 参考

### hcsr501.h - 驱动库 API

#### `void PIR_Init(PIR_Sensor_t* pir, GPIO_TypeDef* port, uint16_t pin)`
初始化传感器对象

**参数**：
- `pir`: 传感器对象指针
- `port`: GPIO端口（如 GPIOB）
- `pin`: GPIO引脚（如 GPIO_PIN_0）

**示例**：
```c
PIR_Sensor_t my_sensor;
PIR_Init(&my_sensor, GPIOB, GPIO_PIN_0);
```

---

#### `PIR_Event_t PIR_Process(PIR_Sensor_t* pir)`
处理传感器（主循环调用）

**返回值**：
- `PIR_EVENT_NONE`: 无事件
- `PIR_EVENT_MOTION_START`: 检测到人来
- `PIR_EVENT_MOTION_END`: 检测到人走
- `PIR_EVENT_PRESENCE_TIMEOUT`: 人持续存在15秒

**示例**：
```c
PIR_Event_t event = PIR_Process(&my_sensor);
if (event == PIR_EVENT_MOTION_START) {
    // 检测到人来，执行相应逻辑
}
```

---

#### `uint8_t PIR_IsMotionDetected(PIR_Sensor_t* pir)`
获取当前是否有运动

**返回值**：
- `1`: 有运动
- `0`: 无运动

---

#### `uint8_t PIR_IsReady(PIR_Sensor_t* pir)`
检查传感器是否预热完成

**返回值**：
- `1`: 已预热
- `0`: 预热中

---

#### `void PIR_ResetTimeout(PIR_Sensor_t* pir)`
重置超时计时器

---

## ⚙️ 配置参数（hcsr501.h）

```c
#define PIR_PREHEAT_TIME      60000   // 预热时间60秒
#define PIR_DEBOUNCE_TIME     5       // 防抖时间5ms
#define PIR_PRESENCE_TIMEOUT  15000   // 持续存在超时15秒
```

**调整建议**：
- 如果需要更快响应，减少 `PIR_PREHEAT_TIME` 到 30000（30秒）
- 如果环境干扰严重，增加 `PIR_DEBOUNCE_TIME` 到 10ms
- 如果希望门开更久，增加 `PIR_PRESENCE_TIMEOUT` 到 30000（30秒）

---

## 🔍 常见问题

### Q1: 编译错误 "undefined reference to PIR_Init"

**原因**：`hcsr501.c` 没有添加到项目

**解决**：
1. Keil中右键 APP 组
2. Add Existing Files
3. 选择 `hcsr501.c`

---

### Q2: window_state 一直是1

**可能原因**：
1. 窗户传感器硬件故障
2. 传感器延迟旋钮设置过大
3. 环境持续触发（热源、移动物体）

**解决方案**：
1. 启用调试输出（`#define DEBUG_PIR_SENSOR`）
2. 查看串口日志，确认是否有 `Motion ended` 事件
3. 如果从未检测到 `Motion ended`，检查硬件

---

### Q3: 传感器一直不触发

**检查清单**：
- [ ] GPIO配置正确（PB0/PB1 设置为输入模式）
- [ ] 传感器供电正常（5V）
- [ ] 传感器接线正确（VCC, GND, OUT）
- [ ] 已等待60秒预热时间
- [ ] `hcsr501_ready` 变量为1

---

## 📝 总结

### 核心优势

1. **彻底解决"一直检测有人"问题**
   - 使用边沿检测，而不是电平检测
   - 准确捕获人来/人走事件

2. **健壮的超时机制**
   - 15秒超时强制关门
   - 不会因传感器延迟复位而卡死

3. **清晰的状态机**
   - 3个状态：空闲→等待刷卡→等待人离开
   - 逻辑简单，易于理解和维护

4. **专业的驱动库设计**
   - 独立封装，可复用
   - 多实例支持
   - 事件驱动，性能高效

---

## 🎉 快速验证

编译烧录后：
1. 在传感器前晃动手 → OLED显示 `window_state` 应该变为1
2. 10秒内不刷卡 → 蜂鸣器响 → `window_state` 变回0
3. 刷卡成功 → 窗户打开 → `window_state` 变为2
4. 手移开 → 5秒后 → 窗户关闭 → `window_state` 变为0

如果以上流程正常，说明驱动库工作正常！
