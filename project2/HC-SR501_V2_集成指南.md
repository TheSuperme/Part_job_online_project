# HC-SR501 人体红外传感器驱动 V2.0 - 集成指南

## 🎯 这是什么？

这是一个**全新编写**的HC-SR501驱动库，专门解决你遇到的问题：

**问题**：window_state 从 1→0 时（蜂鸣器响），传感器GPIO立刻从0→1，导致状态又变回1

**根本原因**：蜂鸣器工作时产生电磁干扰或共地干扰，影响传感器输出

**解决方案**：在蜂鸣器响后，自动屏蔽传感器信号2秒

---

## 📁 新文件列表

你现在有以下**全新文件**：

```
APP/
├── pir_sensor.h        # 新驱动库头文件
├── pir_sensor.c        # 新驱动库实现
├── HW_app_v2.h         # 新应用层头文件
└── HW_app_v2.c         # 新应用层实现（解决蜂鸣器干扰）
```

**注意**：这些是**完全独立**的新文件，不依赖原来的HW_app.c

---

## 🔧 集成步骤（3步完成）

### 步骤1：在Keil中添加新文件

1. 打开Keil MDK项目
2. 在Project窗口，右键 `APP` 组
3. 选择 `Add Existing Files to Group 'APP'`
4. 添加以下2个文件：
   - ✅ `pir_sensor.c`
   - ✅ `HW_app_v2.c`

### 步骤2：修改main.c（只改2行）

打开 `main.c`，找到以下代码：

**原来的代码：**
```c
/* USER CODE BEGIN 2 */
IR_Init();
v_pwmOutFor_Servo_Init();
StepMotor_Init(&htim2);
OLED_init();
v_BodyHw_init();              // ← 这一行要改
v_usart_startWorkInit();
Buzzer_Init(&myBuzzer, GPIOB, GPIO_PIN_12, BUZZER_ACTIVE_HIGH);
scheduler_init();
/* USER CODE END 2 */
```

**改为：**
```c
/* USER CODE BEGIN 2 */
IR_Init();
v_pwmOutFor_Servo_Init();
StepMotor_Init(&htim2);
OLED_init();
HW_Init_V2();                 // ← 改成新函数（第1处修改）
v_usart_startWorkInit();
Buzzer_Init(&myBuzzer, GPIOB, GPIO_PIN_12, BUZZER_ACTIVE_HIGH);
scheduler_init();
/* USER CODE END 2 */
```

### 步骤3：修改bsp_system.h（改1行）

打开 `bsp_system.h`，找到：

**原来的代码：**
```c
#include "HW_app.h"           // ← 这一行要改
```

**改为：**
```c
#include "HW_app_v2.h"        // ← 改成新头文件（第2处修改）
```

### 步骤4：修改schedule.c（改1行）

找到调度器中调用 `v_hw_body_read()` 的地方：

**原来的代码：**
```c
v_hw_body_read();             // ← 这一行要改
```

**改为：**
```c
HW_Process_V2();              // ← 改成新函数（第3处修改）
```

---

## ✅ 编译烧录测试

修改完成后：
1. **编译项目**（Build）
2. **烧录到STM32**
3. **观察OLED**

---

## 🎉 预期效果

### 正常流程

1. **在窗户传感器前晃手**
   - OLED显示：`window_state = 1`

2. **10秒内不刷卡**
   - 蜂鸣器响3秒
   - 传感器被屏蔽2秒（这2秒内即使GPIO变化也会被忽略）
   - OLED显示：`window_state = 0`（保持在0，不会再变回1）

3. **再次晃手**
   - OLED显示：`window_state = 1`

4. **刷卡成功**
   - 窗户打开
   - OLED显示：`window_state = 2`

5. **手移开**
   - 等待5秒
   - 窗户关闭
   - OLED显示：`window_state = 0`

### 关键改进

**旧版本问题**：
```
State 1 → 超时蜂鸣器响 → State 0 → 传感器误触发 → State 1（循环）
```

**新版本修复**：
```
State 1 → 超时蜂鸣器响 → 屏蔽传感器2秒 → State 0（稳定）
```

---

## 🐛 调试模式（可选）

如果需要查看详细日志，可以启用调试输出：

### 启用方法

修改 `HW_app_v2.c` 第24行：

```c
// 将这行：
// #define DEBUG_PIR_V2

// 改为：
#define DEBUG_PIR_V2
```

### 调试输出示例

编译烧录后，串口会显示：

```
[HW_V2] Init complete
[HW_V2] Sensors ready
[WINDOW] 0->1: Motion detected
[WINDOW] 1->0: Timeout, ignore 2s     ← 关键：屏蔽2秒
Door: state=0, motion=0 | Window: state=0, motion=0
```

---

## 🔍 核心改进技术

### 1. 蜂鸣器干扰屏蔽

**代码位置**：`HW_app_v2.c` 第96行、第159行

```c
// 蜂鸣器响后，屏蔽传感器2秒
Buzzer_Beep(&myBuzzer, 3000);
PIR_SetIgnore(&pir_window, 2000);  // ← 关键代码
```

**工作原理**：
- 设置 `ignore_until` 时间戳
- 在这段时间内，`PIR_Update()` 会直接返回0
- 即使GPIO跳变，也不会触发状态改变

### 2. 增强防抖（50ms）

**代码位置**：`pir_sensor.h` 第20行

```c
#define PIR_DEBOUNCE_TIME  50  // 50ms防抖
```

**对比**：
- 旧版本：5ms防抖（容易受毛刺影响）
- 新版本：50ms防抖（更稳定）

### 3. 事件间隔保护

**代码位置**：`pir_sensor.h` 第21行

```c
#define PIR_MIN_EVENT_INTERVAL  1000  // 两次事件最小间隔1秒
```

**作用**：
- 防止快速振荡
- 同一个人只会触发一次检测

### 4. 状态冷却期

**代码位置**：`pir_sensor.h` 第22行

```c
#define PIR_COOLDOWN_TIME  3000  // 状态转换后3秒冷却期
```

**作用**：
- 状态转换后3秒内不接受新触发
- 防止误触发导致快速状态切换

---

## ⚙️ 配置参数调整

如果需要调整时间参数，修改 `pir_sensor.h`：

```c
#define PIR_PREHEAT_TIME        60000   // 预热时间（改为30000可快速测试）
#define PIR_DEBOUNCE_TIME       50      // 防抖时间（增大可更稳定）
#define PIR_MIN_EVENT_INTERVAL  1000    // 事件间隔（减小可更灵敏）
#define PIR_COOLDOWN_TIME       3000    // 冷却期（减小可更快响应）
#define PIR_PRESENCE_TIMEOUT    15000   // 在场超时（调整强制关闭时间）
```

屏蔽时间在 `HW_app_v2.c` 中修改：

```c
PIR_SetIgnore(&pir_window, 2000);  // 改为3000可屏蔽3秒
```

---

## 📊 API 快速参考

### pir_sensor.h - 驱动层API

| 函数 | 功能 | 返回值 |
|------|------|--------|
| `PIR_Init()` | 初始化传感器 | - |
| `PIR_Update()` | 更新状态（主循环调用） | - |
| `PIR_IsMotionDetected()` | 是否检测到运动 | 1=有, 0=无 |
| `PIR_JustDetected()` | 是否刚检测到人来（上升沿） | 1=是, 0=否 |
| `PIR_JustLeft()` | 是否刚检测到人走（下降沿） | 1=是, 0=否 |
| `PIR_IsTimeout()` | 是否在场超时（15秒） | 1=是, 0=否 |
| `PIR_IsReady()` | 是否预热完成 | 1=是, 0=否 |
| `PIR_SetIgnore()` | 屏蔽传感器N毫秒 | - |
| `PIR_Reset()` | 重置传感器状态 | - |

### HW_app_v2.h - 应用层API

| 函数 | 功能 | 调用位置 |
|------|------|----------|
| `HW_Init_V2()` | 初始化 | main.c 初始化部分 |
| `HW_Process_V2()` | 主处理 | scheduler 或主循环 |

---

## ❓ 常见问题

### Q1: 编译错误 "undefined reference to HW_Init_V2"

**原因**：忘记添加 `HW_app_v2.c` 到Keil项目

**解决**：
1. 右键APP组 → Add Existing Files
2. 选择 `HW_app_v2.c` 和 `pir_sensor.c`

---

### Q2: 编译错误 "HW_app_v2.h: No such file"

**原因**：include路径问题

**解决**：
检查 `bsp_system.h` 是否正确包含：
```c
#include "HW_app_v2.h"
```

---

### Q3: window_state 还是会从0跳回1

**检查**：
1. 确认使用了新代码（查看串口是否有 `[HW_V2]` 开头的日志）
2. 启用调试输出，查看是否有 `ignore 2s` 的日志
3. 如果仍然跳变，增加屏蔽时间：
   ```c
   PIR_SetIgnore(&pir_window, 3000); // 改为3秒
   ```

---

### Q4: 我想同时保留旧版本，如何切换？

**方法1：通过宏定义切换**

在 `bsp_system.h` 中：

```c
// 使用新版本
#define USE_PIR_V2
#ifdef USE_PIR_V2
    #include "HW_app_v2.h"
    #define HW_Init    HW_Init_V2
    #define HW_Process HW_Process_V2
#else
    #include "HW_app.h"
    #define HW_Init    v_BodyHw_init
    #define HW_Process v_hw_body_read
#endif
```

然后在 main.c 中：
```c
HW_Init();      // 会自动调用对应版本
```

在 scheduler 中：
```c
HW_Process();   // 会自动调用对应版本
```

**方法2：保持两个版本都编译**

同时添加 `HW_app.c` 和 `HW_app_v2.c` 到项目，根据需要在代码中调用不同函数。

---

## 🎓 技术总结

### 核心问题

蜂鸣器工作时的瞬态电流会引起：
- 共地干扰（地线电位波动）
- 电磁干扰（EMI）
- 供电波动（电源纹波）

这些干扰会导致HC-SR501输出误触发。

### 解决策略

1. **软件屏蔽**：蜂鸣器响后忽略传感器信号2秒（本方案）
2. **硬件隔离**：传感器和蜂鸣器分开供电、分开地线（需要硬件修改）
3. **滤波电容**：在传感器OUT引脚和GND之间加100nF电容（硬件方案）

本驱动采用**软件屏蔽**方案，无需修改硬件，简单有效。

---

## 📝 总结

### 修改内容（仅3处）

1. `main.c` → `v_BodyHw_init()` 改为 `HW_Init_V2()`
2. `bsp_system.h` → `#include "HW_app.h"` 改为 `#include "HW_app_v2.h"`
3. `schedule.c` → `v_hw_body_read()` 改为 `HW_Process_V2()`

### 新增文件（4个）

1. `pir_sensor.h` - 驱动库头文件
2. `pir_sensor.c` - 驱动库实现
3. `HW_app_v2.h` - 应用层头文件
4. `HW_app_v2.c` - 应用层实现

### 核心改进

- ✅ 蜂鸣器干扰自动屏蔽
- ✅ 增强防抖（50ms）
- ✅ 事件间隔保护（1秒）
- ✅ 状态冷却期（3秒）
- ✅ 边沿检测，不依赖timer重置

---

## 🚀 快速开始

1. 在Keil中添加 `pir_sensor.c` 和 `HW_app_v2.c`
2. 修改 `main.c` 和 `bsp_system.h`（见上方）
3. 编译烧录
4. 测试：蜂鸣器响后，`window_state` 应该保持在0，不再跳回1

---

**如果还有问题，启用调试输出（`#define DEBUG_PIR_V2`），把串口日志发给我！**
