# MSPM0 电机与 HC-05 蓝牙示例

MSPM0G3507 的 Code Composer Studio（CCS）工程，包含 PWM 电机控制、编码器、PID、按键、OLED 和 HC-05 蓝牙串口通信示例。

## 移植到自己的电脑

1. 安装 [Code Composer Studio](https://www.ti.com/tool/CCSTUDIO)、MSPM0 SDK 2.11.00.07、SysConfig 1.26.2 和 TI Arm Clang 5.1.1 LTS。通过 CCS 的产品发现或首选项添加 SDK 和编译器，版本与工程配置保持一致。
2. 执行 `git clone https://github.com/12332145456/mspm0-hc05-pwm.git`，或通过 GitHub 的 Code → Download ZIP 下载解压。
3. 在 CCS 选择 File → Import → CCS Projects，浏览至仓库目录并导入工程。如提示找不到 SDK、SysConfig 或编译器，在 CCS 产品配置中指定本机安装路径并重新发现组件。
4. 打开 `empty.syscfg`，确认器件为 MSPM0G3507 LQFP-64，并核对开发板原理图。使用不同封装或开发板时需重新配置外设和引脚，检查冲突并保存。
5. 选择 Debug 构建配置并执行 Build。SysConfig 文件由构建工具生成，不需要从其他电脑复制 Debug 目录。遇到编译错误时检查 SDK、编译器版本和 SysConfig 配置。
6. 连接与开发板匹配的调试器，检查 `targetConfigs/MSPM0G3507.ccxml` 的连接方式，通过 CCS Debug 下载运行。

## HC-05 接线与通信

PA8（UART TX）接 HC-05 RXD，PA9（UART RX）接 HC-05 TXD，PA13 读取 STATE，双方 GND 共地。VCC 电压按所用模块底板说明确认，串口逻辑电平须与 MCU 兼容。PA7 已用于 PWM，不要直接照搬使用 PA7 的教程。

在 `hc05_demo_config.h` 将 `HC05_DEMO_ROLE` 设置为 `HC05_DEMO_ROLE_MASTER` 或 `HC05_DEMO_ROLE_SLAVE` 后分别编译下载。模块自身也要通过 AT 命令配置主从并配对；数据模式为 9600、8N1。完整 AT 配置、故障排查和其他外设说明见 [HC05_SUMMARY.md](HC05_SUMMARY.md)。先单独测试供电、串口和 OLED，再逐步接入电机；电机需合适驱动器和电源并共地。

## 授权

本项目原创代码按 MIT 许可证提供；TI 示例、SDK 和第三方文件适用各自保留的版权和许可证声明。
