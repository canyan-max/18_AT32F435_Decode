---
name: generate-mcu-platform-driver
description: Generate or modify layered drivers for peripherals located inside an MCU, including GPIO, UART/USART, SPI, I2C, I2S/SAI, DMA, timers, ADC, DAC, PWM, watchdogs, interrupts, clocks, and system time. Use when implementing a plat_* MCU capability, mapping logical resource IDs to target instances, configuring DMA/IRQ behavior, isolating vendor SDK types, or integrating an internal peripheral into Keil. Do not use for board-mounted chips, sensors, codecs, memories, displays, radios, or their protocols.
---

# Generate MCU Platform Driver

Implement an MCU capability without importing board-mounted device semantics into the Platform layer.

## Establish facts

Read the repository rules, peripheral-resource document, architecture document, coding standard, current initialization, IRQ entry, target implementation, and project file. Treat the code and project configuration as final facts. Ask before guessing pins, clocks, DMA channels, IRQ priorities, or electrical modes.

## Keep the boundary

Use this dependency direction:

```text
plat_xxx.h → target_xxx.c → MCU SDK/registers
```

- Define a generic MCU capability in `mcu_interface/plat_xxx.h`.
- Map logical IDs to peripheral instances, pins, DMA channels, and flags in the target implementation.
- Keep vendor handles, register addresses, SDK enums, IRQ flags, and pin macros below the public interface.
- Use direct functions for a fixed target implementation; do not add ops merely for uniformity.
- Do not name an external chip or encode its protocol in `plat_*`.

Read [mcu-platform-boundary.md](references/mcu-platform-boundary.md) for interface and resource-table patterns. Read [dma-irq-lifecycle.md](references/dma-irq-lifecycle.md) when DMA, interrupts, callbacks, or continuous buffers are involved.

## Implement

1. Define the capability, legal parameters, ownership, timeout behavior, callback context, concurrency, and start/stop state.
2. Add a logical `*_ID_T` enum ending in `*_NUM` when more than one fixed resource may exist.
3. Validate IDs and parameters before indexing target resource tables.
4. Use the existing generated initialization owner unless the task explicitly migrates that peripheral. Never leave two initialization owners.
5. Keep the IRQ symbol in the generated interrupt file and add only a short user-section forwarder.
6. In ISR paths, read/clear flags, save minimal state, and notify upward. Do not decode protocols, access files, format logs, or run business state machines.
7. Synchronize the Keil Group and only the required include paths.

## Hand off external requirements

If the requested function also involves a board-mounted device, stop this skill's design at the generic MCU capability. Define what the bus can do, then use `generate-external-device-driver` for the device contract and BSP. Examples:

- `plat_i2s` sends PCM; `bsp_cs4344` defines what the DAC accepts.
- `plat_spi` transfers bytes; `bsp_w25qxx` defines flash commands.
- `plat_i2c` performs transactions; `bsp_sensor` defines sensor registers.

## Verify

- Confirm no external-chip names or business semantics appear in Platform/Impl.
- Confirm public headers expose no vendor types.
- Confirm every mapping-table access has an ID bound check.
- Confirm hardware waits have timeouts and async buffer ownership is documented.
- Run the official full build and require 0 errors and 0 warnings.
- Provide a reproducible board test; flash only when explicitly authorized.
