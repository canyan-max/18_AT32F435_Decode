---
name: generate-external-device-driver
description: Generate or modify drivers for devices physically external to the MCU, including board-mounted sensors, codecs, DACs, ADCs, memories, displays, touch controllers, radios, expanders, power ICs, and modules connected through GPIO, UART, SPI, I2C, I2S/SAI, SDIO, PWM, or parallel buses. Use when interpreting an external-chip datasheet, implementing its protocol or signal contract, selecting BSP versus Device/Interface/Binding layers, or separating device semantics from MCU plat_* capabilities. Do not use to implement the MCU bus, DMA, IRQ, pin mux, or target resource mapping itself.
---

# Generate External Device Driver

Implement a board-mounted device without leaking MCU instances or vendor SDK types into its contract.

## Establish facts

Read the repository architecture and coding rules, board resource mapping, current bus APIs, schematic facts supplied by the user, and the external device datasheet. Confirm supply/reset/control pins, bus mode, signal format, timing, supported rates, and board wiring. Do not infer hardware straps or pin connections.

## Classify before adding layers

Choose the shortest truthful path:

```text
Fixed external chip:
Service → BSP chip → plat_bus

Device with business state/policy:
Service → Device → BSP chip → plat_bus

Real replaceability or test substitution:
Device → Interface/ops → Binding → BSP chip → plat_bus
```

Read [external-device-classification.md](references/external-device-classification.md) for the decision rules. Read [stream-device-pattern.md](references/stream-device-pattern.md) for codecs, DACs, displays, LED streams, and devices that consume continuous signals.

## Keep the boundary

- Name the external chip in BSP, not in `plat_*`.
- Let BSP own its register protocol, command framing, electrical/signal mode, startup sequence, and fixed board bus ID.
- Let Device own stable product semantics, validation, state machines, debounce, calibration policy, or status interpretation when those add real value.
- Add ops and Binding only for a real alternate implementation, board variant, or test double.
- Use existing `plat_gpio`, `plat_i2c`, `plat_spi`, `plat_uart`, `plat_i2s`, or other MCU capabilities. If the needed bus capability is absent, hand that subtask to `generate-mcu-platform-driver`.
- Never access MCU registers, DMA flags, IRQ numbers, vendor handles, or pin mux directly from BSP/Device/Service.

## Define the device contract

Document:

- initialization and power/reset sequence;
- accepted data format and legal rates/sizes;
- synchronous timeouts or asynchronous callback context;
- caller/driver buffer ownership and lifetime;
- start, stop, repeated-start, and error recovery behavior;
- concurrency and task/ISR call restrictions;
- conversion from bus errors to `platform_err_t` or device states.

For chips without control registers, do not omit BSP. BSP still owns the board-device identity and signal contract.

## Implement and integrate

1. Implement the chip BSP against generic `plat_*` APIs.
2. Add Device semantics only when the chip BSP alone is not the correct contract for Service.
3. Convert lower-layer events at every public boundary; Service must not process `PLAT_*` events.
4. Keep reusable codecs/parsers in `08_Component`; do not make them depend on the board or RTOS.
5. Add files to matching Keil Groups and add only necessary include paths.

## Verify

- Confirm Service/App do not include the MCU bus header when a BSP device boundary exists.
- Confirm Platform/Impl do not reference the external chip.
- Confirm no unused Device/ops/Binding layers were created.
- Validate protocol framing or continuous signal behavior on hardware.
- Run the official full build and require 0 errors and 0 warnings.
- Flash only when explicitly authorized.
