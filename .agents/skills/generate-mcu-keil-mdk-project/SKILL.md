---
name: generate-mcu-keil-mdk-project
description: Create, migrate, or maintain Keil MDK project structure and build integration, including .uvprojx Groups, include paths, source manifests, device packs, compiler/CPU/FPU options, startup files, scatter files, and generated initialization ownership. Use for Keil project scaffolding or adding already-designed layered source files to MDK. Do not use to design MCU internal peripheral drivers or external-device drivers; use generate-mcu-platform-driver or generate-external-device-driver for those boundaries.
---

# MCU Keil MDK Project Integration

Integrate firmware sources into Keil MDK without redefining driver architecture.

## Collect facts

Confirm MDK version, compiler, device pack, MCU, CPU/FPU options, memory layout, target name, project path, RTOS, and existing generated files. Treat the vendor `.uvprojx` as the base when one exists. Do not invent pack paths or target settings.

## Route driver design

- Use `generate-mcu-platform-driver` for GPIO, UART, SPI, I2C, I2S, DMA, timers, ADC, IRQ, clocks, and other MCU-internal capabilities.
- Use `generate-external-device-driver` for board-mounted chips, sensors, codecs, memories, displays, radios, and modules.
- Return here after file ownership and interfaces are decided, then integrate those files into MDK.

## Integrate

Read [mdk-integration.md](references/mdk-integration.md) for Group and target rules. Read [c-comment-style.md](references/c-comment-style.md) only when creating project-owned file skeletons.

- Preserve vendor startup, system initialization, vector, scatter, pack, and generated peripheral files in external/generated Groups.
- Add project-owned files to their matching Config, App, Service, Device, BSP, Platform, Impl, or Component Groups.
- Add only required include paths; do not expose every directory globally.
- Keep product options in `00_Config`; keep hardware instances and vendor types in target Impl.
- Modify generated files only in documented user sections unless the task explicitly migrates ownership.
- Maintain a source manifest when a vendor generator can overwrite `.uvprojx` changes.

## Create a new skeleton

For a genuinely new project, use `scripts/generate_project.py --kind keil --profile <minimal|layered> --output <empty-directory>`. Do not run it over an existing non-empty project.

## Verify

Run the repository's official full build or `UV4.exe -b`. Require 0 errors and 0 warnings. Confirm every new source object appears in the compile log or linker input; do not trust a stale summary. Do not flash unless explicitly authorized.
