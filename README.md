# 苏熠铎声控灯（高松灯）

> 基于 **STM32F103C8T6 + SU-03T 离线语音模块 + SG90 舵机** 的声控开关灯；
> 复刻自抖音 UP 主「铁花飞～」的语音开关灯作品，并重新设计了 PCB。

```
喊「高松灯」 → 喇叭回一声「咕咕嘎嘎」（20% 音量）
说「开灯」   → 舵机向后摆 45°（90°→45°）→ 回中位 90°
说「关灯」   → 舵机向前摆 45°（90°→135°）→ 回中位 90°
说「春日影」 → 播放《春日影》倒数 15s–5s 那段（20% 音量）
```

## 硬件

- 板子：**90 × 70 mm，2 层，全直插（THT）**，4 个 φ3.2 定位孔
- 电源：USB-C 14P 直插母座 → 自锁开关 → 5V 全板
- CC1/CC2 各接 5.1 kΩ 到 GND → **支持 C 转 C 供电**
- 器件的立创编号、规格见 [hardware/BOM-声控灯-PCB.csv](hardware/BOM-声控灯-PCB.csv)

| 位号 | 器件 | 立创编号 |
|---|---|---|
| U1 / U3 | 1×20 排母 ×2（STM32F103C8T6 最小系统板插座） | C2905423 |
| H1 | 1×4 排母（SU-03T 语音模块） | C2718488 |
| H2 | 1×4 排母（BT24 蓝牙模块，预留） | C2718488 |
| U2 | 1×3 排母（SG90 舵机） | C22373889 |
| SW1 | 8.5×8.5 自锁开关（K8-8585D-L1） | C136690 |
| R1 / R2 | 5.1 kΩ 金属膜电阻（CC 下拉） | C714010 |
| C2 | 100 nF（电源去耦） | C254085 |
| USB1 | USB-C 14P 直插（立式 H12） | C56232632 |

嘉立创 EDA 工程（原理图 + PCB）：[hardware/eda/高松灯.eprj2](hardware/eda/高松灯.eprj2)

## 接线（STM32 侧）

| STM32 引脚 | 板上位置 | 接到 |
|---|---|---|
| PA9 (USART1_TX) | H1 的 RX | SU-03T **B6** (UART1_RXD) |
| PA10 (USART1_RX) | H1 的 TX | SU-03T **B7** (UART1_TXD) |
| PA0 (TIM2_CH1, PWM) | U2 的 SIG | SG90 信号线（橙） |

SU-03T 其它要接的：`VCC → 5V`，`GND → GND`，`MIC+ / MIC− → 咪头`，`SPK+ / SPK− → 喇叭`。

## 固件（STM32）

Keil5 工程在 [firmware/Keil](firmware/Keil)（标准外设库，工程名 `LAMP`），已编译好的 hex 在
[firmware/hex/LAMP.hex](firmware/hex/LAMP.hex)。

源码只有三个文件（`User/` 下）：

| 文件 | 内容 |
|---|---|
| `main.c` | USART1（9600 8N1，RXNE 中断）收指令；主循环驱动舵机摆动 |
| `servo.c` | TIM2_CH1（PA0）50 Hz PWM，`Servo_SetAngle(0~180)` |
| `servo.h` | 函数声明 |

可调的动作参数（`main.c` 顶部）：

```c
#define SERVO_HOME    90    /* 初始位置（舵机中位） */
#define SERVO_SWING   45    /* 摆动角度 */
#define SERVO_HOLD_MS 180   /* 打过去后停多久再回中 */
```

串口协议（SU-03T 发出的帧）：

| 帧 | 含义 |
|---|---|
| `AA 55 01 55 AA` | 开灯 → 舵机 90°→45°→90° |
| `AA 55 02 55 AA` | 关灯 → 舵机 90°→135°→90° |
| `AA 55 03 55 AA` | 备用 → 90°→180°→90° |

## 语音模块配置（SU-03T）

在 [智能公元](https://www.smartpi.cn) 平台配置，产品 `TOMORIN`（照明灯 / 纯离线方案 / SU-03T）：

- 唤醒词：**高松灯**，唤醒回复：**嘿**
- 命令词：
  - `开灯｜打开灯｜把灯打开` → 串口 UART1 发 `AA 55 01 55 AA`，无回复语
  - `关灯｜把灯关了｜关闭灯` → 串口 UART1 发 `AA 55 02 55 AA`，无回复语
  - `春日影｜播放春日影` → 回复语 `春日影`
- 引脚：PB6 = UART1_RX，PB7 = UART1_TX，9600 8N1
- 个性化音频：`嘿` → 咕咕嘎嘎 1.25 s（变幅 20%）；`春日影` → 倒数 15 s–5 s（变幅 20%）

语音词导入表：[voice/SU-03T-语音词导入表.xlsx](voice/SU-03T-语音词导入表.xlsx)（平台的「导入语音词」模板）
烧录用固件：[voice/voice-firmware-20261226002_update.bin](voice/voice-firmware-20261226002_update.bin)

### 烧录 SU-03T（串口）

1. USB-TTL（CH340）接模块：**TXD→B6、RXD→B7、GND→GND**，VCC 由板子 5V 供
2. 打开蜂鸟M 烧录工具，选 `jx_su_03t_release_update.bin`
3. **关掉板子电源 → 点「烧录」→ 立刻再通电**（先点再上电，bootloader 才会握手）
4. 烧完把 B6/B7 接回 H1

## 目录

```
takamatsu-voice-lamp/
├── firmware/
│   ├── Keil/         Keil5 工程（LAMP，STD 外设库）
│   └── hex/          LAMP.hex（已编译）
├── hardware/
│   ├── eda/          嘉立创EDA 原理图 + PCB 工程
│   └── BOM-声控灯-PCB.csv
├── voice/
│   ├── SU-03T-语音词导入表.xlsx
│   └── voice-firmware-20261226002_update.bin
└── docs/
    ├── i灯tv-语音开关灯-逆向分析与复刻清单-v3.docx
    └── images/
```

## 踩过的坑（复刻请留意）

- **USB-C 必须是 14P 直立式 H12、脚距 0.95 mm、四脚插**（C56232632）；常见的 0.5 mm 卧式插不进。
- 自锁开关的 8.5×8.5 才是淘宝常见规格（SPEF110100 那种 9.4×9 已经买不到）。
- SU-03T 串口烧录是**先点烧录、再上电**，不是反过来。
- 平台的「音量」滑块只作用于 **TTS 合成音**；上传的「个性化音频」要改音量只能改音频文件本身。
- 上电后若 Blue Pill 电源灯不亮：多半是**排母错位一针 / 插反**，拔下来重新插（USB 口朝板子左侧 `USB` 丝印）。
- 舵机初始位 90°（中位），装舵盘时先上电到 90° 再按上去。

## License

MIT
