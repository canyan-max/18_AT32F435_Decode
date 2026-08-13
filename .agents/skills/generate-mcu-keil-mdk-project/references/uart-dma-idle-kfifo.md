# UART circular DMA + IDLE + KFIFO pattern

Use this pattern for continuous variable-length streams whose frames may be
larger than the DMA buffer.

## Data path

```text
UART RX → circular DMA buffer → HT/TC/IDLE synchronization → caller KFIFO
        → ISR notification → one consumer task → byte-stream parser
```

Keep parsing and logging out of the ISR. The ISR may clear flags, calculate the
new DMA region, copy it into the FIFO, record an event, and wake a task with the
RTOS `FromISR` API.

## Resource state

Keep these fields private to Impl:

```c
typedef struct TARGET_UART_CFG_T
{
    usart_type *p_uart;
    dma_channel_type *p_rx_dma;
    uint32_t rx_dma_global_flag;
    uint32_t rx_dma_half_flag;
    uint32_t rx_dma_full_flag;
    uint32_t rx_dma_error_flag;
} target_uart_cfg_t;

typedef struct TARGET_UART_RX_T
{
    kfifo_t fifo;
    plat_uart_rx_cb_t callback;
    uint16_t dma_last_pos;
    uint8_t is_started;
} target_uart_rx_t;
```

The DMA buffer may be smaller than a protocol frame. Size the KFIFO for burst
absorption and make it a power of two. A 512-byte DMA ring with an 8192-byte
KFIFO is a suitable starting point for 1024–2048-byte frames at 115200 baud.

## Synchronization algorithm

1. Compute `dma_pos = ring_size - dma_remaining`.
2. Compare `dma_pos` with `dma_last_pos`.
3. Copy one contiguous region, or two regions when the ring wrapped.
4. Mark overflow if `kfifo_put()` accepted fewer bytes than requested.
5. Store `dma_pos` as the next `dma_last_pos`.
6. Notify the task with DATA plus IDLE/ERROR as applicable.

Start DMA only after the caller-owned FIFO buffer and callback state are valid.
Document that the callback runs in interrupt context and that the FIFO has one
producer (ISR) and one consumer (task).

## Verification

- Build with 0 errors and 0 warnings.
- Test a frame larger than the DMA ring.
- Test multiple back-to-back frames and repeated sessions.
- Test CRC/error recovery and FIFO overflow reporting.
- Measure the UART ISR duration on hardware when a sub-10-us budget applies.
