# Configuration and hardware resource mapping

Keep product configuration and target resource mapping separate.

## Product configuration

Place feature switches and tunable values in `00_Config/project_config.h` (or
the repository's equivalent):

```c
#define CONFIG_PROTO_UART_RX_FIFO_SIZE  8192U
#define CONFIG_PROTO_UART_READ_SIZE     256U
#define CONFIG_PROTO_TASK_STACK_SIZE    1024U
#define CONFIG_SD_TEST_FILE_PATH        "0:/test.mp3"
#define CONFIG_SD_TEST_DUMP_SIZE        1024U
```

Do not place vendor headers, register addresses, GPIO port pointers, peripheral
instances, DMA channels, or interrupt flags in this file.

## Public logical IDs

Expose fixed board capabilities through IDs in the MCU interface:

```c
typedef enum PLAT_GPIO_ID_T
{
    PLAT_GPIO_SW3 = 0U,
    PLAT_GPIO_LED3,
    PLAT_GPIO_NUM
} plat_gpio_id_t;
```

Validate `id < *_NUM` before indexing any resource table.

## Private target resource tables

Map IDs to vendor resources only in Impl:

```c
typedef struct TARGET_GPIO_CFG_T
{
    gpio_type *p_port;
    uint16_t pin;
} target_gpio_cfg_t;

static const target_gpio_cfg_t gpio_cfg[PLAT_GPIO_NUM] =
{
    {PA3_SW3_GPIO_PORT, PA3_SW3_PIN},
    {PD10_LED3_GPIO_PORT, PD10_LED3_PIN}
};
```

For UART, keep the UART instance, RX DMA channel, and channel-specific flags in
one private table. Driver logic must use the selected table entry rather than
repeat `USARTx` or `DMAx_CHANNELy` throughout the file.

Create a separate board-selection layer only when multiple real PCB mappings
exist. Do not add a second hardware-config source of truth for a single board.
