# MCU Platform Boundary

## Contract ownership

The MCU reference manual defines the capability. A `plat_*` API describes what the MCU can perform, not why the product performs it and not which external chip consumes it.

| Belongs in Platform/Impl | Does not belong |
| --- | --- |
| UART send/receive | Modbus/file-transfer state machine |
| I2S PCM stream | CS4344 playback policy |
| SPI transaction | Flash/display commands |
| GPIO read/write | Button debounce or power sequencing policy |
| DMA events | Audio decoder buffer policy |

## Public interface pattern

```c
typedef enum PLAT_BUS_ID_T
{
    PLAT_BUS_1 = 0U,
    PLAT_BUS_NUM
} plat_bus_id_t;

platform_err_t plat_bus_start(plat_bus_id_t id,
                              uint8_t      *p_buffer,
                              uint16_t      size);
```

Document buffer ownership, lifetime, callback context, legal size/alignment, repeated-start behavior, and stop semantics.

## Target resource table

```c
typedef struct TARGET_BUS_CFG_T
{
    vendor_bus_type   *p_bus;
    vendor_dma_type   *p_dma;
    uint32_t           half_flag;
    uint32_t           full_flag;
    uint32_t           error_flag;
} target_bus_cfg_t;

static const target_bus_cfg_t bus_cfg[PLAT_BUS_NUM] = { /* mapping */ };
```

Validate `id < PLAT_BUS_NUM` before indexing. Keep this table private to the target implementation.

## Error boundary

Return `platform_err_t`. Translate invalid arguments, busy state, timeout, and hardware failure inside Platform/Impl. Do not leak SDK status enums.
