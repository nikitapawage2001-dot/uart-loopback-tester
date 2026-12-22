# UART loopback tester for Linux

Check whether a serial port returns a six-byte binary pattern unchanged. The C program uses termios for raw 115200 baud, 8N1 communication and poll for a one-second deadline. It handles fragmented reads and restores the previous settings on normal exit.

## Try it without hardware

On Linux with GCC, Make and the glibc development headers installed, run

    make test

The C tests in `test.c` use a pseudo-terminal to simulate a split echo, a corrupted byte and a partial reply. The mismatch and timeout messages are expected. Look for `3/3 tests passed`. Each test also checks that the original port settings were restored.

## Test a USB UART adapter

Use a dedicated, disconnected USB UART adapter with its own TX and RX pins linked together. Leave power pins unconnected. Avoid active console ports because the tool discards pending input and sends binary data.

    make
    ./uart /dev/ttyUSB0

Replace the example path with your adapter's device path.

    PASS - all 6 bytes matched

The pattern 00 55 AA FF 0D 0A exercises null bytes, alternating bits and line endings. An incorrect byte produces an offset and both hex values. Offsets start at zero.

| Exit code | Meaning |
| --- | --- |
| 0 | All six bytes matched |
| 1 | Usage, configuration or I/O error |
| 2 | Deadline expired |
| 3 | Data mismatch |

Virtual tests verify software behavior. Physical UART timing and electrical signals still require hardware validation.
