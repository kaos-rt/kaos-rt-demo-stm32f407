# KAOS-RT demo for STM32F407

**English** · [Русский](README.ru.md)

This demo project targets the STM32F407ZET6 Black Board and uses STM32CubeMX,
STM32 HAL, and CMake. A KAOS-RT state machine reports uptime once per
second over RTT through ST-Link by default. USART1 TX DMA is also
available as a build option.

## Build

Clone the repository with its KAOS-RT submodule:

```sh
git clone --recurse-submodules https://github.com/kaos-rt/kaos-rt-demo-stm32f407.git
cd kaos-rt-demo-stm32f407
```

For an existing checkout, run `git submodule update --init`.

Open the project root in VS Code and select the `Debug` CMake configure preset.
To build from a terminal, make CMake, Ninja, and `arm-none-eabi-gcc` available
on `PATH`, then run:

```sh
cmake --preset Debug
cmake --build --preset Debug
```

The build was verified with GNU Tools for STM32 (GCC 15.3.1). The output is
`build/Debug/kaos-rt-demo-stm32f407.elf`. Use the `Release` preset for an optimized
build.

### Kernel footprint

GNU Tools for STM32 15.3.1, `Release` (`-Os`), profiling off, one state machine
and one timer. Both builds use SRAM bit-band by default.

| Size in bytes | RTT | USART1 DMA |
| --- | ---: | ---: |
| Kernel Flash in the demo | **774** | **818** |
| Kernel Flash with the full API | 1,058 | 1,074 |
| Kernel Flash with the full API and bit-band disabled | 1,062 | 1,078 |
| Static kernel RAM | **52** | **52** |
| Complete demo image (`.bin`) | 10,536 | 13,860 |

Kernel size in the demo comes from the linker map for `fsm.c` after unused
functions are removed.
The full API rows retain all public functions. The USART build adds the
`Sys_UartTxDone` event. Static RAM excludes the stack and application buffers.

Each additional state machine costs 12 bytes of RAM and each timer slot costs
24 bytes. The free-slot bitmap grows by 4 bytes at slots 33, 65, 97 and so on.

## Board configuration

Open [the .ioc file](kaos-rt-demo-stm32f407.ioc) in STM32CubeMX to edit the board
configuration. The project uses an 8 MHz HSE and a 168 MHz system clock. TIM2 is
configured for a 1 µs count and has its global interrupt enabled. SysTick
provides the HAL time base. KAOS-RT uses TIM2 for both microsecond uptime
and 8 µs logical ticks (125 kHz).

With profiling disabled, `append_event()` uses SRAM bit-band by default
to set a single event. Posting a mask and taking pending events still
use IRQ masking. Configure with `-DKAOS_BITBAND_EVENTS=OFF` to use IRQ
masking when posting a single event as well.

## Flash from VS Code

1. Open the project root in VS Code with the STM32CubeIDE extension installed.
   Select the `Debug` CMake preset and connect ST-Link to the board over SWD.
2. In **Run and Debug**, select **STM32F407: Flash and Debug (ST-Link)** and
   press **F5**. The [launch configuration](.vscode/launch.json) builds the
   active preset, programs its ELF, and verifies the write.
3. The debugger stops at `main()`. Press **Continue** to run the firmware.

### Flash and run without a debugger

Install OpenOCD 0.12 or later and stop any OpenOCD instance already using
ST-Link for RTT. In **Run and Debug** select **STM32F407: Flash and Run (ST-Link)**
and press **F5**. This action builds the `Debug` preset, writes and verifies
the ELF, resets the MCU to start the firmware, and releases ST-Link.
The launch closes automatically after a successful write.

## View RTT in VS Code

1. If you used **Flash and Debug**, stop the debug session and press **RESET**
   on the board. After **Flash and Run**, the firmware is already running.
2. Install OpenOCD 0.12 or later (`brew install open-ocd` on macOS). Open
   **Terminal → New Terminal** in VS Code and run this from the project root:

   ```sh
   openocd -f openocd-rtt.cfg
   ```

3. Open a second terminal in VS Code and run the Python 3 reader:

   ```sh
   python3 read-rtt.py
   ```

You should see lines such as `uptime: 1 s`. RTT uses SWDIO and SWCLK through
ST-Link. There is no terminal baud rate to configure.

In [main.c](Core/Src/main.c), one periodic KAOS-RT timer posts `Sys_Timeout`
to `FSM_Uptime`. The callback calls `printf()`, and `_write()` passes its output
to a 64-byte RTT ring buffer. The reader requests one line at a time, so
there is no backlog of uptime messages while it is closed. On connection
the reader synchronizes first and shows only fresh replies. Use one reader
at a time and press **Ctrl+C** to close it. See the [OpenOCD RTT documentation](https://openocd.org/doc-release/html/General-Commands.html).

## View output over USART1

Select UART at configure time and flash the rebuilt ELF:

```sh
cmake --preset Debug -DKAOS_PRINTF_UART=ON
cmake --build --preset Debug
```

Use a 3.3 V USB-to-UART adapter. Connect PA9 (TX) to the adapter's RX,
PA10 (RX) to TX, and connect the grounds. Open the serial port at
**115200, 8N1**, with flow control disabled. PA9 and GND are sufficient
for reading the output.

`printf()` copies each line into a static buffer and starts USART1 TX
through DMA2 Stream 7, Channel 4. The USART1 completion interrupt
posts `Sys_UartTxDone`. The uptime state machine handles the event
and releases the buffer. A write made while the buffer is busy is dropped.

To switch back to RTT, configure with `-DKAOS_PRINTF_UART=OFF` and rebuild.

## License

Original demo code and documentation are licensed under the
[Apache License 2.0](LICENSE). The STM32CubeMX-generated files, STM32 HAL,
and CMSIS retain their copyright notices and applicable license terms.
See the [STM32 HAL license](Drivers/STM32F4xx_HAL_Driver/LICENSE.txt) and
[CMSIS license](Drivers/CMSIS/LICENSE.txt).
