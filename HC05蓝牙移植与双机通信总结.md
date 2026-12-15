# HC-05 蓝牙移植与双机通信总结

## 1. 项目目标

在两块立创·天猛星 MSPM0G3507 开发板之间使用两个 HC-05 蓝牙模块进行透明串口通信：

- 一个 HC-05 配置为蓝牙主机；
- 另一个 HC-05 配置为蓝牙从机；
- 两边 MCU UART 数据模式波特率均为 9600；
- 主机开发板每秒发送一次递增整数：`1`、`2`、`3`、`4`……；
- 从机开发板接收完整消息并显示到 OLED 第四行；
- 主机 OLED 同步显示当前发送值，便于对照测试；
- 保留原有电机、编码器、PID、按键和 OLED 显示功能。

参考教程：

- [立创开发板 HC-05 蓝牙模块移植教程](https://wiki.lckfb.com/zh-hans/dmx/module/rf/hc05-bluetooth-module.html)

## 2. 当前开发环境

| 项目 | 配置 |
|---|---|
| MCU | MSPM0G3507 |
| 封装 | LQFP-64（PM） |
| 工程类型 | CCS + SysConfig + DriverLib |
| MSPM0 SDK | 2.11.00.07 |
| SysConfig | 1.26.2 |
| 编译器验证版本 | TI Arm Clang 5.1.1 LTS |
| SysConfig 初始化函数 | `SYSCFG_DL_init()` |
| HC-05 数据波特率 | 9600，8-N-1 |
| HC-05 AT 模式常用波特率 | 38400，8-N-1 |

## 3. 硬件接线

两块开发板与各自 HC-05 的接线完全相同：

| HC-05 | MSPM0G3507 | 说明 |
|---|---|---|
| VCC | 5V | 常见带底板 HC-05 支持约 3.6～6V 供电 |
| GND | GND | 必须共地 |
| RXD | PA8 | MCU UART1 TX，发送到 HC-05 RXD |
| TXD | PA9 | MCU UART1 RX，接收 HC-05 TXD |
| STATE | PA13 | 连接状态输入，高电平表示已连接 |
| EN/KEY | 不接 | 正常透明传输模式不需要 |

串口连接必须交叉：

```text
MSPM0 PA8  (TX)  ---> HC-05 RXD
MSPM0 PA9  (RX)  <--- HC-05 TXD
```

### PA13 的选择原因

立创原教程使用 PA7 读取 HC-05 STATE，但当前工程已经将 PA7 用作 `PWM_B` 输出。如果继续使用 PA7，会破坏电机 B 的 PWM 功能，因此本工程将 HC-05 STATE 改到空闲的 PA13。

## 4. HC-05 主从模块配置

HC-05 的“蓝牙主机/从机角色”保存在模块内部，与 MSPM0 程序中的“发送端/接收端角色”是两件事，但两者应对应起来。

### 4.1 进入 AT 模式

建议使用 USB 转 TTL 模块配置：

1. HC-05 TXD、RXD 与 USB-TTL 的 RXD、TXD 交叉连接；
2. GND 共地；
3. 按住 HC-05 板载按键再上电；
4. 模块指示灯进入较慢的闪烁状态；
5. 串口工具选择 `38400，8-N-1`；
6. 每条命令结尾发送 `\r\n`，或勾选“发送新行”。

注意：AT 模式通常使用 38400，正常透明数据模式使用本项目设置的 9600。

### 4.2 配置从机模块

```text
AT
AT+ORGL
AT+ROLE=0
AT+NAME=HC05_SLAVE
AT+UART=9600,0,0
AT+PSWD=1234
AT+ADDR?
```

记录从机返回地址，例如：

```text
+ADDR:1234:56:ABCDEF
```

### 4.3 配置主机模块

```text
AT
AT+ORGL
AT+ROLE=1
AT+NAME=HC05_MASTER
AT+UART=9600,0,0
AT+CMODE=0
AT+BIND=1234,56,ABCDEF
```

`AT+BIND` 填入从机地址，并将地址中的冒号改成逗号。

部分 HC-05 固件还需要执行：

```text
AT+INIT
AT+PAIR=1234,56,ABCDEF,20
AT+LINK=1234,56,ABCDEF
```

如果 `AT+INIT` 返回 `ERROR:(17)`，通常表示模块已经初始化。不同批次或兼容模块的 AT 指令行为可能略有不同，应以实际返回信息为准。

### 4.4 退出 AT 模式

1. 两个模块全部断电；
2. 松开模块按键；
3. 重新上电；
4. 模块进入正常透明数据模式；
5. 主机自动尝试连接已绑定的从机。

## 5. SysConfig 配置

可编辑配置源为 `empty.syscfg`，不要直接修改 `Debug/ti_msp_dl_config.c` 或 `Debug/ti_msp_dl_config.h`。

当前 HC-05 配置：

```javascript
GPIO5.$name                         = "HC05";
GPIO5.port                          = "PORTA";
GPIO5.associatedPins[0].$name       = "STATE";
GPIO5.associatedPins[0].direction   = "INPUT";
GPIO5.associatedPins[0].pin.$assign = "PA13";

UART1.$name                    = "UART_1";
UART1.targetBaudRate           = 9600;
UART1.enabledInterrupts        = ["RX"];
UART1.peripheral.$assign       = "UART1";
UART1.peripheral.rxPin.$assign = "PA9";
UART1.peripheral.txPin.$assign = "PA8";
```

经过同版本 SysConfig 生成后确认的主要宏：

```c
#define UART_1_INST          UART1
#define UART_1_INST_INT_IRQN UART1_INT_IRQn
#define UART_1_BAUD_RATE     (9600)
#define HC05_PORT            (GPIOA)
#define HC05_STATE_PIN       (DL_GPIO_PIN_13)
```

## 6. 新增和修改的文件

| 文件 | 作用 |
|---|---|
| `hc05.c` | HC-05 UART 驱动、发送接口、RX 中断环形缓冲、STATE 检测 |
| `hc05.h` | HC-05 驱动公开接口 |
| `hc05_demo.c` | 主机每秒发送递增整数、从机按行接收、OLED 消息交付 |
| `hc05_demo.h` | 主从通信 demo 接口 |
| `hc05_demo_config.h` | 编译时选择主机或从机固件角色 |
| `empty.syscfg` | 增加 UART1 和 HC-05 STATE GPIO 配置 |
| `empty.c` | 接入 HC-05 demo，并在 OLED 第四行显示 TX/RX 信息 |
| `encoder.c/.h` | 提供现有 SysTick 毫秒计数读取接口，用于非阻塞 1 秒调度 |

## 7. HC-05 驱动接口

初始化：

```c
HC05_Init();
```

发送字符串：

```c
HC05_SendString("123\r\n");
```

读取一个字节：

```c
int16_t data = HC05_ReadByte();

if (data >= 0) {
    uint8_t receivedByte = (uint8_t)data;
}
```

获取模块连接状态：

```c
if (HC05_IsConnected()) {
    /* STATE 为高电平，蓝牙已经连接 */
}
```

UART ISR 只负责将字节写入 128 字节环形缓冲，不在中断中进行 OLED/I2C 操作、字符串解析或长时间阻塞发送。

## 8. 主机和从机固件角色选择

角色配置文件：`hc05_demo_config.h`。

该文件中只有一个最终生效的角色定义，任何时候只能选择一个角色。

### 8.1 烧录主机开发板

将角色定义改成：

```c
#define HC05_DEMO_ROLE HC05_DEMO_ROLE_MASTER
```

然后：

1. CCS 执行 Clean/Rebuild；
2. 确认没有编译错误；
3. 烧录连接“主机 HC-05 模块”的开发板；
4. 烧录完成后第一块板中的程序不会因为后续修改工程而改变。

### 8.2 烧录从机开发板

再将角色定义改成：

```c
#define HC05_DEMO_ROLE HC05_DEMO_ROLE_SLAVE
```

然后：

1. 再次执行 Clean/Rebuild；
2. 烧录连接“从机 HC-05 模块”的开发板。

当前工程默认配置为：

```c
#define HC05_DEMO_ROLE HC05_DEMO_ROLE_SLAVE
```

不要仅修改宏后直接烧录旧的 `Debug/PWM.out`，必须重新构建，否则烧录进去的仍然是上一次的角色。

## 9. 主从通信协议

主机使用工程已有的 1 ms SysTick 时间戳进行非阻塞调度，不使用 `delay_ms(1000)`，因此不会暂停主循环中的按键、OLED 和其他前台逻辑。

连接成功后，主机每隔约 1000 ms 发送：

```text
1\r\n
2\r\n
3\r\n
4\r\n
...
```

从机以 `\r` 或 `\n` 作为一条消息的结束标志。收到完整数字后，将其保存给主循环并刷新 OLED。

主机只在 `HC05_IsConnected()` 返回真时发送。断开连接后暂停发送和递增，重新连接后继续。

## 10. OLED 显示

OLED 前三行继续显示原有电机和 PID 信息，第四行用于蓝牙通信：

### 主机 OLED

上电但尚未发送：

```text
TX:master
```

连接成功后：

```text
TX:1
TX:2
TX:3
TX:4
```

每秒更新一次。

### 从机 OLED

等待数据：

```text
RX:waiting
```

收到主机数据后：

```text
RX:1
RX:2
RX:3
RX:4
```

每收到一条完整消息更新一次。

OLED 第四行最多显示消息前 18 个 ASCII 字符。短消息会使用空格覆盖上一条消息的残留字符。当前字库只支持可打印 ASCII，UTF-8 中文数据会显示成 `?`。

## 11. 完整测试步骤

1. 将两个 HC-05 分别配置成主机和从机；
2. 确认两个模块透明数据模式波特率都是 9600；
3. 按接线表连接两块开发板；
4. 将工程切换为 `HC05_DEMO_ROLE_MASTER`，Clean/Rebuild 后烧录主机板；
5. 将工程切换为 `HC05_DEMO_ROLE_SLAVE`，Clean/Rebuild 后烧录从机板；
6. 两块板同时上电；
7. 观察 HC-05 指示灯由未连接时的快闪变为连接后的慢闪、双闪或其他稳定配对节奏；
8. 观察主机 OLED 从 `TX:master` 变为 `TX:1`；
9. 观察从机 OLED 从 `RX:waiting` 变为 `RX:1`；
10. 此后两边应同步显示 2、3、4……。

期望数据流：

```text
主机 MSPM0 --UART1/9600--> 主机 HC-05
主机 HC-05 ===== 蓝牙无线链路 ===== 从机 HC-05
从机 HC-05 --UART1/9600--> 从机 MSPM0 --> OLED
```

## 12. 常见问题排查

### 12.1 两个 HC-05 一直快速闪烁

可能原因：

- 主从角色没有正确配置；
- 主机绑定的从机地址错误；
- 两个模块仍处于 AT 模式；
- 模块供电或天线环境异常；
- 兼容模块 AT 固件与常见 HC-05 指令存在差异。

### 12.2 模块显示已连接，但主机一直显示 `TX:master`

重点检查：

- HC-05 STATE 是否连接到 PA13；
- PA13 是否能在连接后读到高电平；
- 烧录的是否确实是主机角色固件；
- 修改角色后是否执行了 Clean/Rebuild。

主机代码需要 STATE 为高电平才会开始发送。

### 12.3 主机显示递增，从机一直显示 `RX:waiting`

重点检查：

- 两边数据波特率是否都是 9600；
- 主机 PA8 是否接主机 HC-05 RXD；
- 从机 HC-05 TXD 是否接从机 PA9；
- 两边 GND 是否正确连接；
- 从机开发板是否烧录了从机角色固件；
- UART TX/RX 是否接反。

### 12.4 从机偶尔不更新

数据帧必须以 `\r` 或 `\n` 结束。当前主机发送格式已经包含 `\r\n`。

如果以后自行调用发送接口，应使用：

```c
HC05_SendString("hello\r\n");
```

而不是只发送：

```c
HC05_SendString("hello");
```

### 12.5 OLED 出现问号

当前 OLED 字库只支持 ASCII。数字和英文可以正常显示，UTF-8 中文会被替换为 `?`。

## 13. 已完成的验证

已完成以下软件级验证：

- MSPM0 SysConfig 静态项目检查通过；
- 使用 SysConfig 1.26.2 和 MSPM0 SDK 2.11.00.07 成功生成配置；
- 确认 UART1、PA8、PA9、PA13 和 9600 波特率生成宏正确；
- 使用 TI Arm Clang 5.1.1 LTS 对主机角色完整编译和链接通过；
- 使用 TI Arm Clang 5.1.1 LTS 对从机角色完整编译和链接通过；
- 临时验证生成物已清理，没有手动修改工程中的 SysConfig 生成文件。

尚未由本次工作实际观察两块硬件的无线通信和 OLED 显示，因此最终硬件验证仍需要按第 11 节执行。

## 14. 后续扩展建议

当前数字递增 demo 验证成功后，可以继续扩展为：

- 主机发送目标转速，例如 `SPEED:60\r\n`；
- 从机解析命令并调用 `PID_SetTargetSpeedRPM()`；
- 从机返回实际编码器转速；
- 增加校验和、帧头和帧尾，避免复杂数据误解析；
- 增加接收超时和断线保护；
- 使用环形消息队列保存多条数据，避免高频数据覆盖；
- 为 OLED 增加多行滚动显示或中文点阵字库。
