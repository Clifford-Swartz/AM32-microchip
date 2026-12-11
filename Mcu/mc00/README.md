# AM32 Port for Microchip PIC32CM1216MC00032 (`Mcu/mc00`)

Bare-metal AM32 ESC firmware HAL targeting Microchip's **PIC32CM1216MC00032** (5V Arm Cortex-M0+, QFN-32 5×5 mm, 128 KB Flash + 4 KB Data Flash, 16 KB SRAM).

Designed around Microchip's shared SAM/PIC32CM peripheral IP (`TCC`, `AC`, `EVSYS`, `DMAC`, `SERCOM`, `TC`, `ADC`, `NVMCTRL`) so the HAL scales cleanly across **PIC32CM MC00**, **PIC32CM JH00/JH01** (CAN-FD), **SAMC21**, **SAMD21**, and **SAMD51/SAME51** (120 MHz Cortex-M4F + CAN-FD).

## Clock Tree
| Generator | Source / Divider | Frequency | Consumers |
| :--- | :--- | :--- | :--- |
| `GCLK0` | `OSC48M / 1` | **48.000 MHz** | CPU (`MCLK`), `TCC2` (DShot600/300), `SERCOM1`, `SERCOM3`, `AC`, `ADC0`, `EIC`, `EVSYS` |
| `GCLK1` | `FDPLL96M` (`GCLK2 × 48`) | **96.000 MHz** | `TCC0` 3-phase complementary PWM (`DIV2` = 48 MHz default, or `DIV1` = 96 MHz w/ `MC00_TCC0_96MHZ`) |
| `GCLK2` | `OSC48M / 24` | **2.000 MHz** | `FDPLL96M` reference, `TC0` (`COM_TIMER`, 0.5 µs/tick), `TC1` (`INTERVAL_TIMER`, 0.5 µs/tick) |
| `GCLK3` | `OSC48M / 48` | **1.000 MHz** | `TC2` (`UTILITY_TIMER`, 1.0 µs/tick), `TC3` (`TEN_KHZ_TIMER`, 10 kHz), `TCC2` (Servo PWM) |
| `GCLK4` | `OSC48M / 10` | **4.800 MHz** | `TCC2` (Input auto-detect matching 48 MHz / 10) |

## Reference QFN-32 Pinout (`PIC32CM_REF_MC00`)
| Signal | Pin | Peripheral Function |
| :--- | :--- | :--- |
| Phase A High / Low | `PA08` / `PA14` | `TCC0/WO[0]` (MUX E) / `TCC0/WO[4]` (MUX F) |
| Phase B High / Low | `PA09` / `PA15` | `TCC0/WO[1]` (MUX E) / `TCC0/WO[5]` (MUX F) |
| Phase C High / Low | `PA10` / `PA16` | `TCC0/WO[2]` (MUX F) / `TCC0/WO[6]` (MUX F) |
| BEMF Virtual Neutral | `PA04` | `AC/AIN[0]` (MUXNEG) |
| BEMF Phase A / B / C | `PA05` / `PA06` / `PA07` | `AC/AIN[1..3]` (MUXPOS) |
| Single-Wire DShot / Servo / Bootloader | `PA22` | RX: `EIC/EXTINT[6]` → `EVSYS CH0` → `TCC2 MC0` → `DMAC CH0`<br>TX (BiDir GCR): `SERCOM3/PAD[0]` SPI MOSI ← `DMAC CH3` |
| Battery Voltage / Current / Temp | `PA02` / `PA03` / `PA11` | `ADC0/AIN[0,1,11]` (`SEQCTRL` → `DMAC CH1`) |
| KISS Telemetry TX (115200) | `PA00` | `SERCOM1/PAD[0]` (MUX D, `DMAC CH2`) |
| Status LED (optional) | `PA17` | GPIO output |
| SWD Debug | `PA30` / `PA31` | `SWCLK` / `SWDIO` |

## Flash Map (128 KB — Stock AM32 Configurator Compatible)
- `0x00000000 – 0x00000FDF`: 4 KB AM32 single-wire bootloader (`AM32_MC00_BOOTLOADER_PA22`)
- `0x00000FE0 – 0x00000FFF`: Bootloader `.devinfo` (32 B)
- `0x00001000 – 0x000010FF`: Application vector table (`SCB->VTOR = 0x1000`)
- `0x00001100 – 0x0001F7DF`: Application code & rodata
- `0x0001F7E0 – 0x0001F7FF`: `.file_name` (32 B)
- `0x0001F800 – 0x0001FFFF`: 2 KB EEPROM settings (256 B rows / 64 B pages; `eeprom.c` also supports dedicated 4 KB Data Flash at `0x00400000`)

## Build
```bash
# Main firmware
make arm_sdk_install   # once
make PIC32CM_REF_MC00

# Companion 4 KB bootloader (in AM32-bootloader repo)
make AM32_MC00_BOOTLOADER_PA22
```
