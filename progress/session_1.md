# Session 1 — I²C bus, BMP280 and MPU9250 · Salim and Yahya

**TP1, §§2.1–2.4** · **Board** NUCLEO-F446RE · **Date** 11/12/2026

## STM32 setup

We configured the board in STM32CubeMX and built the firmware with STM32CubeIDE. The console runs on USART2 (PA2/PA3) through the ST-LINK virtual COM port (COM7) at 115200 baud, 8N1. `printf` is redirected by `__io_putchar` in `stm32f4xx_hal_msp.c`. I²C1 runs on PB8 (SCL) and PB9 (SDA) at 100 kHz. USART1 (PA9/PA10) is kept for the Raspberry Pi link in TP2, and CAN1 (PA11/PA12) for TP4.

## Datasheet values

| Sensor | I²C address | Registers and values |
| --- | --- | --- |
| BMP280 | `0x77` (SDO high, `0x76` if low); HAL address `0xEE` | ID `0xD0` = `0x58`; ctrl_meas `0xF4` = **`0x57`** (T ×2, P ×16, normal mode); calibration `0x88`–`0xA1` (26 bytes, 16-bit values, LSB first); pressure `0xF7`–`0xF9`, temperature `0xFA`–`0xFC` (20 bits) |
| MPU9250 | `0x68` (`0x69` if AD0 high) | WHO_AM_I `0x75` = `0x71`; wake-up: write `0x00` to `0x6B`; accelerometer `0x3B`–`0x40` (16-bit values, MSB first, ±2 g = 16384 LSB/g) |

## Results

We read the BMP280 chip ID (**`0x58`**), then wrote the configuration and read it back (**`0x57`**). We first configured the probes, then wired them to SCL and SDA with the grounds connected together. Displaying the frames took some time, because Autoset did not capture them; we then set the timebase and trigger by hand. On the oscilloscope we decoded the first byte of the frame: a START, then **`0xEE`** (address 0x77 plus the write bit), with each bit read while SCL is high. When no frame is sent, SCL and SDA both stay at 3.3 V (idle state, pulled up). SCL runs at about 100 kHz, and the rising edges are rounded by the pull-up resistors.

We read all calibration registers in one transfer at startup. Every second, the main loop reads the raw temperature and pressure and applies the Bosch 32-bit integer compensation. Temperature must be compensated first because it computes `t_fine`. We measured **T ≈ 25 °C** and **P ≈ 1013.3 hPa**. With the board lying flat, the accelerometer gave X ≈ 34, Y ≈ 15 and **Z ≈ 1043 mg**, which is about 1 g.

## Issues

The CubeIDE build failed because the whole CMSIS pack (DSP, NN, RTOS2…) was compiled. We excluded those folders from the build in `.cproject`. The CMake build is not affected. `__io_putchar` was defined twice, so we kept only the one in `msp.c`. "Error opening COM7 (5)" means another console already holds the port.

## Next session

We committed our work at the end of this session (commit `dc96d39`). Next, we start TP2. We will set up the Pi Zero (SD card, SSH, serial port enabled with `raspi-config`) and connect USART1 to GPIO14/15, with TX and RX crossed and a common ground. Finally, we will drive the STM32 from Python with `pyserial`.
