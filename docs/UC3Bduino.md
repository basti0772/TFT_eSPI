# UC3Bduino port

The UC3B port targets AT32UC3B0256 with the UC3Bduino development branch
`codex/spi-dma-tftespi` (0.10.0-dev). The library is based on TFT_eSPI 2.5.44.
UC3Bduino's centrally defined ARDUINO_ARCH_UC3B selects this processor port.

## Checkpoint 1

CompileSmoke compiles with real AVR32-GCC/G++ 4.3.2 and C++98 through normal
Arduino library discovery. It uses a global TFT_eSPI instance and regular
graphics methods. The core supplies constructor startup, virtual Print byte
dispatch, a small owning String API and flash-memory helpers. A bounded 4-KiB
heap supports ordinary libc/String calls. No full C++ standard library is used.

UC3B-specific conditional changes move C++11 field initialization into existing
constructors and use const for constexpr float constants. Other processor
implementations keep their selected paths. Existing copyright/license notices
remain applicable. The new UC3B processor files are original MIT code.

## Reference setup

User_Setups/Setup_UC3B_ILI9341.h is selected automatically for UC3B unless an
explicit USER_SETUP_LOADED configuration is supplied. Defaults match the owner's
confirmed 12-MHz assembly. MOSI=PA14, MISO=PA25, SCK=PA15, CS=PA16/SS,
DC=PA03/A0, RST=PA04/A1. Values are Arduino logical names/indices. BL is left
unmanaged because its circuitry is not specified. Write-only display operation
does not require MISO. The initial requested SPI clock is 1 MHz.

Install the matching development core in a separate sketchbook, then place this
fork's library directory under sketchbook/libraries/TFT_eSPI. Restart the IDE
and select UC3Bduino AT32UC3B0256. Compile examples/UC3Bduino/CompileSmoke. The
output must identify this library and the development core, not an old release.

The ordinary demo/benchmark and optional PDCA integration follow in checkpoints
2 and 3. Hardware output for this port is NOT TESTED at checkpoint 1.

Checkpoint 1 validation: CompileSmoke PASS with AVR32-GCC/G++ 4.3.2, 16652 bytes flash and 6680 bytes reserved/global SRAM including the 4-KiB heap and 1-KiB stack. ELF/HEX/BIN bounds PASS. All 21 existing Arduino examples compiled and passed layout checks. All 33 native regression test executables PASS. Physical TFT_eSPI output is not yet tested.

## Checkpoint 2: ordinary TFT_eSPI hardware SPI

The regular ILI9341_Test example uses TFT_eSPI init, fillScreen, drawPixel,
drawLine, drawCircle, rectangles, scaled GLCD text and a running counter. It
keeps the existing native SPI implementation. The UC3B-only setSPIFrequency(hz)
method changes the next write transaction when idle. Core divider rounding is
still authoritative. Invalid mid-transaction clock changes are rejected.

The host port test compiles the real processor pushBlock/pushPixels functions
with the real Arduino SPI wrapper and a fake HAL, checking RGB565, byte swapping,
unaligned source data, clock selection and stopping after an injected fault.

Hardware on 2026-12-03: protected automatic upload, readback and CDC return PASS.
Build c12f1f81-be74-4ea6-93f6-79a3023ca08b was independently read over CDC with
SPI error 0. The owner selected the visual acceptance option confirming text,
rectangles, lines/circle, counter and blinking LED. Touch and SD were absent.
The hardware image used 21180 flash bytes and 5740 reserved/global SRAM bytes,
including the 4-KiB heap and 1-KiB stack. No framebuffer was allocated.

| Requested Hz | Calculated Hz | Fill us | 1000 pixels us | 100 rectangles us | Text us |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1000000 | 1000000 | 6599986 | 402652 | 3491156 | 64321 |
| 4000000 | 4000000 | 5784744 | 360107 | 3061144 | 55804 |
| 8000000 | 6000000 | 5375420 | 338716 | 2845026 | 51540 |
| 12000000 | 6000000 | 5375349 | 338575 | 2845015 | 51506 |

Times are real micros() measurements. Frequencies are calculated from the
confirmed 12-MHz board profile, without physical clock measurement. Polling
and per-byte overhead dominate these baseline results. This is the non-DMA
comparison baseline. All-rotation visual inspection, readback from the TFT,
touch/SD and electrical timing remain unverified. Local evidence is retained
under .scratch/tftespi/stage2-*. No DMA hardware pass is claimed here.

Checkpoint 2 validation: all 21 existing Arduino examples and their protected layouts PASS; all 33 native Core regression executables PASS; TFT_eSPI processor port test PASS; real normal-SPI demo and owner visual acceptance PASS. Checkpoint 3 implementation begins after this commit.
