# Session 1 — STM32 setup and BMP280 identification

**TP1, §§2.1–2.3** · **Board** NUCLEO-F446RE

## STM32 setup

We configured the board in STM32CubeMX, generated a CMake project, then built and flashed the firmware using STM32CubeIDE. The pin assignments for this session were:

| Peripheral | Pins | Purpose |
| --- | --- | --- |
| I²C1 | PB8 (SCL), PB9 (SDA) | BMP280 |
| USART2 | PA2 (TX), PA3 (RX) | ST-LINK USB serial console |
| USART1 | PA9 (TX), PA10 (RX) | Raspberry Pi link in TP2 |
| CAN1 | PA11 (RX), PA12 (TX) | Initial assignment for TP4 |

We tested `printf` redirection with a UART echo at 115200 baud (8N1) and confirmed that both receive and transmit worked.

## BMP280 identification

We looked up the I²C address and chip ID in the Bosch datasheet. The SDO pin selects the 7-bit address. SDO low gives `0x76` and SDO high gives `0x77`. Our sensor PCB responded at **`0x77`**. The STM32 HAL receives the address shifted left by one bit to leave space for the read/write bit.

Using `HAL_I2C_Master_Transmit`, we sent the register address `0xD0`. After a successful write, we used `HAL_I2C_Master_Receive` to read one byte and printed it over USART2. We checked the returned chip ID against the datasheet value of **`0x58`**.

