# FatFs file Service pattern

Place mount/open/read/close workflow in Service. Keep task creation and RTOS
waiting in App, and keep SDIO/block-device code in generated/vendor layers.
Do not add Device/ops/Binding when FatFs is the only required abstraction and
there is no real replaceable storage implementation.

## Minimal interface

```c
platform_err_t sd_file_service_init(void);
platform_err_t sd_file_service_dump(const char *p_path, uint32_t max_bytes);
```

Mount once during Service initialization. Validate the path, non-zero limit,
and initialized state. On every successful `f_open()`, close the file on all
later exit paths.

Read binary files into a bounded `uint8_t` buffer and use a hex-dump logger:

```c
while(total_read < max_bytes)
{
    remaining = max_bytes - total_read;
    request_size = (remaining < sizeof(read_buffer))
                       ? (UINT)remaining
                       : (UINT)sizeof(read_buffer);

    result = f_read(&file, read_buffer, request_size, &bytes_read);
    if(FR_OK != result)
    {
        (void)f_close(&file);
        return PLATFORM_ERR_HW;
    }
    if(0U == bytes_read)
    {
        break;
    }

    plat_log_hexdump("FILE", 16U, read_buffer, (uint16_t)bytes_read);
    total_read += bytes_read;
}
```

Never print MP3 or other binary data with `%s`.

## Long file names

- `FF_USE_LFN=2` stores the LFN working buffer on the caller's stack.
- `FF_MAX_LFN=255` requires roughly 512 bytes or more of additional stack per
  active FatFs operation; measure the task stack high-water mark.
- `FF_LFN_UNICODE=0` uses the configured OEM code page. Enabling LFN alone does
  not guarantee Chinese filename support.
- `f_mount()` and volume-management operations are not made reentrant merely by
  `FF_FS_REENTRANT=1`; define clear ownership for mounting and unmounting.

For an initial board test, print the file size and a bounded prefix such as
1024 bytes. Do not dump an entire multi-megabyte media file at 115200 baud.
