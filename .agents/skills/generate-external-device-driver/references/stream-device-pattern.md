# External Stream Device Pattern

Use for registerless or continuous-stream devices such as CS4344, shift-register LED chains, simple parallel displays, and serializers.

```text
App event loop
    ↓ business events
Service buffer/stream policy
    ↓ device-format buffers
ExternalChip signal contract
    ↓
BSP board stream capability
    ↓ generic bus operations
plat_i2s / plat_spi / plat_pwm / ...
    ↓
target Impl
```

## ExternalChip responsibilities

- Declare the chip data format, channel/order requirements, legal rates, and clock relationship.
- Remain independent from BSP, `plat_*`, board IDs, MCU vendor types, and RTOS.
- For a passive device, expose validation or encoding only; do not invent lifecycle state.

## BSP responsibilities

- Map the chip contract to the board stream format and start/stop contract.
- Select the fixed board bus ID internally.
- Keep the caller buffer alive contract explicit.
- Translate bus half/full/error events to device events.
- Handle reset, mute, enable, or power pins if present.

The absence of control registers does not remove the external-device boundary.

## Service responsibilities

- Produce/refill data according to device events.
- Convert device events to business events if App must observe them.
- Own file/decoder/pipeline policy.
- Never handle DMA flags or `PLAT_BUS_EVENT_*` directly.

## Example

```text
app_audio_player → audio_player_service → bsp_audio_output
    → CS4344 component + plat_i2s → at32f435_i2s → MCU SDK
```

The MP3 decoder remains an independent reusable component and does not include BSP, Platform, or RTOS headers.
