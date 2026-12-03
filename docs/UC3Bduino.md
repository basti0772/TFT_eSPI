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
