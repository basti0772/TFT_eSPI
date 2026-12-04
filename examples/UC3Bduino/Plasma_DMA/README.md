# UC3B integer plasma with PDCA ping-pong

Open Plasma_DMA.ino from TFT_eSPI's UC3Bduino examples. It renders an animated
320x240 RGB565 plasma and integrates a three-line performance HUD into the
stream. The required core is UC3Bduino 0.10.0-dev with SPI_HAS_DMA_RELOAD,
queueDMA() and dmaReleasedBuffers(); use the matching codex/spi-dma-tftespi core
branch and this codex/uc3b-support TFT_eSPI fork. An older Boards Manager core
does not provide this streaming extension.

## Confirmed reference assembly

AT32UC3B0256, 12-MHz crystal, SPI route 0. MOSI=PA14, SCK=PA15,
optional MISO=PA25, TFT CS=PA16/SS, DC=PA03/A0, RESET=PA04/A1.
Landscape rotation 1, 320x240. Existing backlight supply is left unmanaged.
Touch/SD are disconnected; reserved selects A3/A5/A6/A7 are held HIGH.
The red PA23 active-low LED blinks in the animation loop.

The demo requests the already hardware-tested 6-MHz SPI setting, the maximum
calculated rate of this 12-MHz core profile (SCBR=2). It does not change CPU
clocks, PLLs, USB identity or the protected DFU backend.

## Integer renderer and memory

- An offline-generated 256-entry sine LUT is stored in mapped flash. There is
  no runtime floating point, sin(), sqrt() or per-pixel division/modulo.
- Four moving sine terms are combined using row/column/diagonal caches. Their
  bounded sum maps to a 256-entry RGB565 palette. Four pixels are written per
  loop iteration; the palette contains wire-order words, avoiding a staging
  copy or byte-swap pass. Endianness is handled when constructing the palette.
- The 5x7 HUD uses the existing library font, a 960-byte monochrome mask and
  bounded integer formatting. It is rendered into the same bands as the plasma.
- Two aligned 320x8 RGB565 banks use 5120 bytes each, 10240 bytes together.
  The plasma caches/palette/HUD use 2912 bytes. There is no full framebuffer,
  dynamic allocation, sprite or full-screen image copy.

## DMA ownership and continuous streaming

TFT_eSPI performs initialization, rotation, startWrite(), a single full-screen
setAddrWindow(), and endWrite(). Between those commands the sketch submits
raw wire-order bytes directly to the core SPI TX PDCA. This intentionally
bypasses pushPixelsDMA's 1-KiB staging/conversion path, while retaining the
library's display setup and CS/DC/transaction handling.

PDCA channel 0 transmits one bank and MARR/TCRR holds the next. The CPU renders
only a bank whose ticket has been released by dmaReleasedBuffers(). Reload is
observed before the current transfer count, avoiding premature ownership
release. Once the first source is consumed, the queued source becomes active
in hardware, and the CPU can refill the old bank. Do not mix other DMA pixel
calls or reset the DMA session while tracking these tickets.

CS stays LOW and DC stays in data mode for all 30 bands. There is no software
stop/reconfiguration between banks when reload is ready. Hardware can reload
immediately if a late submission finds TCR already zero; if the bus has fully
drained, queueDMA safely starts a new transfer. Rendering the next frame's
first bank is overlapped with the final bank of the current frame. The final
wait includes SPI TXEMPTY before the library releases CS. Buffer release and
SPI-shifter completion are different events. Failures cancel through SPI.end
and halt the demo before any failed transfer's sources are reused.

This is continuous PDCA buffer chaining, not a claim that SCK has no electrical
gaps between characters/frames. No logic analyzer or oscilloscope was used.

## Measurements shown on screen and USB

- FPS / FRAME: end-to-end frame rate/time over approximately one-second windows,
  including window commands, USB/measurement overhead and waits.
- RENDER: measured preparation, palette/HUD work and band generation for a
  frame, excluding explicit DMA waits. This overlaps DMA and must not be added
  to the complete stream time to estimate FPS. It is not a CPU-load percentage.
- WAIT: foreground time blocked waiting for buffer release/final completion.
- DMA: 153600 bytes per frame divided by first submission to final TXEMPTY,
  aggregated per window. Units are decimal kB/s, 1000 bytes/s. This includes
  any refill pauses; it is achieved stream throughput, not an electrical SCK
  measurement or an ideal/theoretical bandwidth figure.

The HUD uses the latest completed measurement window. USB SerialUSB at 115200
baud repeats a unique build identity, advancing frame count and metrics. The
sketch never waits for a connected serial monitor.

## Build, flash and checks

Install the matching development core and fork in a separate Arduino profile
as described in docs/UC3Bduino.md. With the already configured profile used in
this project, run from the UC3Bduino checkout:

```powershell
arduino-cli --config-file .scratch/tftespi/cli.yaml compile `
  --fqbn uc3bduino:avr32:uc3b0256 --build-path .scratch/tftespi/plasma-build `
  .scratch/TFT_eSPI/examples/UC3Bduino/Plasma_DMA
python tests/verify_firmware.py .scratch/tftespi/plasma-build --basename Plasma_DMA.ino
arduino-cli --config-file .scratch/tftespi/cli.yaml upload `
  --fqbn uc3bduino:avr32:uc3b0256 --port COM8 --input-dir .scratch/tftespi/plasma-build `
  .scratch/TFT_eSPI/examples/UC3Bduino/Plasma_DMA
```

Use the actual application port, close its serial monitor before upload, and
retain the locally configured, confirmed legacy auto-reset opt-in. The core's
protected uploader handles DFU identity, application bounds and readback.

The host kernel test is tests/uc3b_plasma_test.cpp, compiled with the TFT_eSPI
root in the include path. It checks all 256 phases against scalar reference
pixels, wire byte order, HUD clipping, formatting limits and buffer canaries.
Core SPI/MMIO tests check queued ownership, tickets including wrap, FIFO-full
rejection, idle restart, abort/recovery and final shifter completion.

## Actual reference-board run

Build 75925ecd-ce72-47b0-8b81-dc9611439c6c passed real AVR32-GCC/G++ 4.3.2,
ELF/HEX/BIN bounds, protected automatic upload/readback and CDC return on COM8.
Twenty performance reports through frame 105 showed SPI/DMA error 0:

| Metric | Observed value |
| --- | ---: |
| End-to-end FPS | 4.53 to 4.55 |
| Median frame time | 220.336 ms |
| Median rendering time | 82.687 ms |
| Median foreground wait | 133.632 ms |
| Achieved DMA stream throughput | 701 kB/s |
| Calculated SPI frequency | 6 MHz |
| Flash, normal development label | 27200 bytes |
| Flash, unique hardware build | 27228 bytes |
| Global/reserved SRAM | 20044 bytes |

SRAM includes the core's reserved 4096-byte heap and 1024-byte stack. There are
12720 bytes outside global/reserved sections; this is not an expandable heap.
Ideal 6-MHz/8 bandwidth is 750 kB/s and 4.88 full frames/s; measured throughput
is about 93.5% of that ideal. These are separate calculated and measured values.
Visual acceptance is pending the owner's display observation. Local evidence:
.scratch/tftespi/plasma-{build-id.txt,hardware-build.log,upload.log,cdc.log,result.json}.


Plasma regression validation: all 21 existing core Arduino examples rebuilt and
passed protected ELF/HEX/BIN bounds/SRAM/undefined-symbol checks. CompileSmoke,
ILI9341_Test and ILI9341_DMA_Benchmark passed the same real AVR32-GCC 4.3.2
checks with the reload-capable core. All 33 native core regression executables,
the TFT processor port test and the exhaustive plasma kernel test PASS. The
final reload test additionally exercises 32-bit ticket wrap. Packaging metadata
PASS: 0.10.0-dev, 193 source files. Firmware source and the guarded DMA memory
contract were unchanged after the measured hardware run.
