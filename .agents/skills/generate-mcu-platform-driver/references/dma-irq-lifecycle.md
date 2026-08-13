# DMA and IRQ Lifecycle

## Initialization

- Preserve one configuration owner.
- Configure the channel while disabled.
- Clear stale flags before enabling a transfer.
- Prepare the buffer before enabling DMA or the peripheral request.
- Define the safe stop order for DMA and peripheral clocks/data flow.

## Continuous transfer

For circular or ping-pong DMA, define:

- buffer element width and alignment;
- total count and half boundaries;
- who may write each half and when;
- half/full/error event semantics;
- underrun/overrun behavior;
- whether callbacks occur in ISR context.

## IRQ entry

Keep vector symbols in the generated IRQ source. Forward to one target handler from a user section. The handler should clear only owned flags and emit a bounded event. Use RTOS `FromISR` APIs only in the App/OS boundary, unless the architecture deliberately provides an OS port.

## Verification

Measure waveform/frequency for signal peripherals, confirm flag clearing and buffer wrap, inject or observe error behavior, and measure stack high-water marks for tasks consuming events.
