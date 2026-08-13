# External Device Classification

## Fixed BSP only

Use `Service → BSP → plat_bus` when the board has one fixed chip and the service can depend on that device capability. Examples: CS4344 DAC, fixed W25Q flash, fixed LCD controller.

Do not create ops for visual symmetry.

## Add Device

Use Device when there is meaningful hardware-independent semantics or state, such as:

- battery percentage and health from raw measurements;
- button debounce and press classification;
- calibrated temperature and fault state;
- storage policy spanning chip operations.

Device must not know ports, bus instances, registers, or chip SDK types.

## Add Interface/Binding

Add these only when at least one is real:

- multiple supported chips or PCB variants;
- production and test/mock implementations;
- Service/Device must remain unchanged when the implementation changes.

Binding connects the stable interface to BSP and translates errors. It must not duplicate the chip protocol.

## Boundary test

Ask what change should force this file to change:

- Change MCU only: Platform/Impl changes.
- Change external chip only: BSP changes.
- Change product behavior only: App/Service/Device changes.

A file affected by unrelated categories likely crosses a boundary.
