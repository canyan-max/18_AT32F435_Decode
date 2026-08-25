# MCU Platform 驱动架构

本文只讨论 MCU 内部外设和 MCU 提供的通用能力。GPIO、UART、SPI、I2C、I2S、DMA、Timer、ADC、PWM、Watchdog、时钟和系统时间均属于本域。

外部 DAC、传感器、Flash、屏幕、无线模块及其协议不属于本域；遇到这些内容转到 `.agents/外部设备驱动架构.md`。

## 1. 契约来源与依赖路径

MCU 参考手册、数据手册、启动文件、厂商 SDK 和当前工程配置定义本域事实。

```text
03_Platform/mcu_interface/plat_xxx.h
                    ↓
04_Impl/mcu_attain/at32f435_xxx.c
                    ↓
             AT32 SDK / registers
```

`plat_*` 表达 MCU 能做什么，不表达产品为什么使用该能力，也不表达哪个外部芯片消费它。

| Platform 可以表达 | Platform 不得表达 |
| --- | --- |
| UART 收发 | 文件传输协议状态机 |
| I2S PCM 循环发送 | CS4344 播放策略 |
| SPI 字节事务 | Flash、LCD 命令 |
| GPIO 读写 | 按键去抖、电源业务状态 |
| DMA half/full/error | 音频解码和文件填充策略 |

## 2. 公共接口

- 公共头文件只包含固定宽度类型、`platform_err_t` 和通用 MCU 能力定义。
- 不暴露 `gpio_type`、`spi_type`、DMA 通道指针、寄存器地址、SDK 状态枚举和芯片专属宏。
- `plat_*` 保留外设类别专用的 ID 类型，但不得定义 `LED3`、`SW4`、协议串口等板级语义 ID。
- 固定装配资源的语义 ID 和数量由 `00_Board/board_resources.h` 定义。
- 只有资源确实在运行时动态创建或选择时才使用不透明句柄。
- 单一目标实现使用直接函数，不为了形式统一增加 ops。

示例：

```c
typedef uint8_t plat_i2s_id_t;
```

公共 API 必须说明：

- 合法参数、速率、长度和对齐；
- 调用发生在任务还是 ISR；
- 是否允许多任务并发；
- 同步等待超时；
- 异步缓冲区所有权和生命周期；
- start/stop、重复启动和错误恢复行为；
- 回调发生的上下文。

## 3. AT32 资源映射

`00_Board/board_resources.h` 定义与厂商无关的板级语义 ID；目标绑定头定义这些资源对应的厂商引脚或实例，并且只能由 MCU Impl 包含。实际外设实例、引脚、复用、DMA 通道和中断标志集中放在 `04_Impl/mcu_attain/` 的私有资源表：

```c
typedef struct AT32F435_I2S_CFG_T
{
    spi_type         *p_i2s;
    dma_channel_type *p_tx_dma;
    uint32_t          half_flag;
    uint32_t          full_flag;
    uint32_t          error_flag;
} at32f435_i2s_cfg_t;
```

- 索引资源表前必须检查 `id < BOARD_*_RESOURCE_NUM`，固定资源表必须有编译期尺寸检查。
- SDK 返回值和标志在 Impl 内转换成 `platform_err_t` 或 Platform 事件。
- `00_Board/project_config.h` 不得保存 AT32 外设实例、端口、引脚或 DMA 标志；这些目标映射只能放在目标绑定头中。
- 引脚、时钟、DMA 和 IRQ 最终事实以 `.agents/外设资源.md`、当前代码和 `.uvprojx` 为准。

## 4. 初始化所有权

当前工程的生成初始化入口是 `project/src/main.c` 中的 `wk_*` 流程：

- Impl 默认消费已经初始化的资源，不得静默重复配置。
- 如果 Platform API 需要运行期重新配置，应明确哪些寄存器允许更新，并保证外设和 DMA 已安全停止。
- 将初始化迁入 Platform 时必须逐外设迁移，并在同一次修改中删除旧入口。
- 调度器启动前后是否可调用必须写入接口说明。

## 5. DMA 与连续缓冲

循环或双缓冲 DMA 必须定义：

- 数据元素宽度、地址对齐和总计数；
- half/full 边界；
- DMA 正在读取哪个半区，调用方何时可以写另一个半区；
- half/full/error 事件含义；
- underrun、overrun 和 DMA 错误后的行为；
- start 前缓冲区必须已经有效；
- stop 时外设请求、DMA 通道和标志的安全关闭顺序。

配置流程优先为：禁用通道 → 清旧标志 → 配置地址/计数 → 准备数据 → 开 DMA → 开外设请求。

## 6. IRQ 边界

- IRQ 符号留在 `project/src/at32f435_437_int.c`。
- 只在厂商 user code 区转发到一个对应的 `plat_*_irq_handler()`。
- Impl IRQ handler 只读/清本驱动拥有的标志、保存最小状态和上报有界事件。
- ISR 内禁止日志格式化、文件访问、协议解析、解码和业务状态机。
- RTOS `FromISR` API 原则上留在 App/OS 边界；除非工程明确引入 OS port。
- ISR 与任务共享多字节状态或缓冲区时，单独使用 `volatile` 不构成并发保护。

## 7. 与 External Device 的交接

Platform 到通用 MCU 能力即停止，不继续解释外部器件：

```text
plat_i2s 发送 PCM      → bsp_audio_output 绑定板级音频通路
plat_spi 传输字节      → bsp_storage 绑定板级存储通路
plat_i2c 执行事务      → bsp_sensor_input 绑定板级传感通路
```

具体 CS4344、W25Qxx 或传感器寄存器契约属于 `08_Component/ExternalChip`；BSP 只负责把这些契约与当前板级资源组合起来。

换 MCU 时允许修改 `plat_*` 的目标实现和资源映射；不得要求修改 BSP、Service 或 Device。

## 8. 验证清单

1. Platform/Impl 没有外部芯片型号和业务语义。
2. 公共头文件没有 AT32 类型或寄存器资源。
3. 所有资源表索引、参数、数组和硬件等待都有边界或超时。
4. 初始化所有者唯一，DMA 生命周期和 IRQ 清标志路径明确。
5. 新文件已进入正确 Keil Group，链接输入可确认。
6. 全量编译 0 error、0 warning。
7. 波形、频率、DMA wrap、错误路径和任务栈高水位有板上验证方法。
