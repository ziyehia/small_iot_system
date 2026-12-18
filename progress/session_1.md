# Session 1 — Reading I²C sensors

Salim and Yehia · 11 December 2026 · TP1, sections 2.1–2.4

## Setting up the STM32

We configured the NUCLEO-F446RE in CubeMX, then built and flashed the firmware in CubeIDE. Echoing a character from the PC through `printf` confirmed that we could send and receive over the console before using it to inspect sensor readings.

| Peripheral | STM32 pins | Use |
| --- | --- | --- |
| I²C1 | PB8 (SCL), PB9 (SDA) | Shared sensor bus at 100 kHz |
| USART2 | PA2 (TX), PA3 (RX) | ST-LINK console at 115200 baud, 8N1 |
| USART1 | PA9 (TX), PA10 (RX) | Raspberry Pi link planned for TP2 |
| CAN1 | PA11 (RX), PA12 (TX) | Initial assignment for TP4 |

## Finding the BMP280 on the bus

Our first attempt at `0x76` failed. The datasheet explained that the SDO pin selects the last address bit. Our PCB answered at **`0x77`**. We passed that 7-bit address shifted left by one to the STM32 HAL, which sets the read/write bit. We sent the address of the ID register, then requested one byte. The reply, **`0x58`**, matched the datasheet. Reading a known ID checks both the address and the register-read sequence.

Autoset missed the transfer, so we adjusted the scope trigger and timebase manually. Both lines idled at 3.3 V, with rounded rising edges from the pull-ups and bus capacitance. SDA fell while SCL was high, marking START. Sampling SDA while SCL was high gave **`0xEE`** for the first byte, which combines the seven address bits with a zero for write. After the address byte, the sensor pulls SDA low on the ninth clock to acknowledge. If SDA stays high, check the address, power and wiring. After the final data byte of a read, the controller leaves SDA high on the ninth clock to signal completion (NACK).

## From raw bytes to physical measurements

We set the BMP280 to normal mode with temperature oversampling ×2 and pressure oversampling ×16, then read the settings back. At startup, we read the factory calibration coefficients in one transfer. Each second, we assembled the 20-bit readings and used Bosch’s 32-bit integer compensation. We compensated temperature first because pressure uses its intermediate result, `t_fine`. We measured about **26 °C and 1013.3 hPa**.

For the MPU-9250, we decoded each axis as a signed 16-bit value, most significant byte first, and applied the scale for the ±2 g range. With the board flat, we measured **34, 15 and 1043 mg** on X, Y and Z. Two axes close to zero and one close to 1 g were consistent with gravity along the board’s vertical axis.
