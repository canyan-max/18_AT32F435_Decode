---
name: generate-mcu-keil-mdk-project
description: Generate or migrate a layered MCU firmware project for Keil MDK. Use when creating or organizing an MDK-ARM project, separating Config/App/Service/Platform/Impl code from vendor-generated files, introducing logical peripheral IDs and private hardware resource tables, or adding UART DMA+IDLE+KFIFO and FatFs file-service patterns.
---

# MCU Keil MDK Project Generator

Create a portable source architecture while treating `.uvprojx`, device packs,
startup files, scatter files, and vendor-generated initialization as external
target content.

## Collect inputs

Confirm MDK version, device/pack, compiler version, project path, board name, RTOS, and required peripherals. Do not invent a `.uvprojx` for an unknown device pack or compiler configuration; create or import into the vendor-provided MDK project instead.

Read only the references required by the task:

- Keil Groups/include paths: [mdk-integration.md](references/mdk-integration.md)
- New project-owned C/H files: [c-comment-style.md](references/c-comment-style.md)
- Layer selection and basic APIs: [layered-code-patterns.md](references/layered-code-patterns.md)
- Product configuration versus hardware mapping: [config-and-resource-mapping.md](references/config-and-resource-mapping.md)
- UART circular DMA receive: [uart-dma-idle-kfifo.md](references/uart-dma-idle-kfifo.md)
- FatFs file access Service: [fatfs-file-service.md](references/fatfs-file-service.md)

## Generate source layout

Use the repository's existing layer names. For a new skeleton, generate the
portable `00_Board` through `05_Impl/<target>` layout. In an existing project,
do not rename layers merely to match the generator. Apply the referenced C and
header style to new project-owned files and retain vendor code in place.

## MDK integration

- Add project-owned files to Groups matching their layer: Board, App, Service, Device, Device Interface, Platform Common, BSP, BSP Binding, Port Interface, and Implementation.
- Keep startup, system initialization, vectors, scatter file, vendor drivers, device pack, and RTOS kernel in separate external Groups.
- Add include paths only for public headers required by each Group; do not add every repository directory globally.
- Define CPU/FPU options, memory layout, device-pack settings, and target macros in MDK Target Options, not shared application headers.
- Keep board mapping in `00_Board`, product options in App/Service, and vendor handle types below `05_Impl`.
- If the repository uses `00_Config`, keep only product options, feature switches,
  paths, capacities, and task sizes there. Keep peripheral instances, pins, DMA
  channels, and vendor types in the target Impl resource table.
- Maintain a plain-text Group/source manifest if a vendor tool owns `.uvprojx` regeneration.

## Verify

Build the active target with the repository's official command or `UV4.exe -b`.
Require 0 errors and 0 warnings. For hardware changes, run the smallest board
test that exercises every modified path; do not infer runtime success from a
successful build.



## Generate minimal or layered skeleton

Run scripts/generate_project.py --kind <cmake|keil> --profile <minimal|layered> --output <empty-directory>. Use minimal for Board/App/BSP/Port/Impl. Use layered when Service, Device, Interface, and Binding are needed. The generator refuses to overwrite non-empty directories.
