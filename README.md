# STM32 sensor interface and Raspberry Pi serial link

The NUCLEO-F446RE reads a BMP280 and an MPU-9250 over I²C. A Raspberry Pi Zero W requests measurements from the STM32 over UART. The STM32 firmware uses the STM32 HAL, and the Raspberry Pi client uses Python 3 and pySerial.

## TP1 — Reading I²C sensors

### STM32 setup

We configured the STM32 in CubeMX and built and flashed the firmware in CubeIDE. We verified the ST-LINK USB serial console with a character echo through `printf`. The console uses **USART2** on PA2 (TX) and PA3 (RX) at 115200 baud, 8N1. The sensor bus uses **I²C1** on PB8 (SCL) and PB9 (SDA) at 100 kHz.

### BMP280

The BMP280 uses the 7-bit address `111011X`, where the SDO pin sets the last bit. SDO at GND gives `0x76` and SDO at VDDIO gives `0x77`. Our PCB responded at **`0x77`**. We pass `0x77U << 1` to the STM32 HAL, which supplies the read/write bit.

We selected the ID register, then read one byte and obtained `0x58`. On the scope, SDA fell while SCL was high (START), followed by the write address byte `0xEE`. Both lines idled at about 3.3 V and had rounded rising edges due to the pull-ups and bus capacitance. An ACK pulls SDA low on the ninth clock. At the end of a read, the controller sends a NACK after the last byte.

| Register | Meaning |
| --- | --- |
| `0xD0` | Chip ID. The expected value is `0x58`. |
| `0xF4` | Measurement control. We wrote and read back `0x57` for normal mode, temperature oversampling ×2 and pressure oversampling ×16. |
| `0x88–0xA1` | Calibration block, read in one transaction at startup. The 16-bit coefficients use little-endian byte order. The coefficient data ends at `0x9F`. |
| `0xF7–0xF9` | Raw pressure, 20 bits. |
| `0xFA–0xFC` | Raw temperature, 20 bits. |

Each raw measurement packs the MSB, LSB and upper nibble of the XLSB. The firmware applies Bosch’s 32-bit integer compensation to temperature first, because pressure compensation uses the resulting `t_fine`. Temperature comes out in hundredths of a degree Celsius and pressure in pascals. Our TP1 readings were about **26 °C and 1013.3 hPa**. [Compensation routines in the firmware](emb/STM32/iot_sensor_motor_stm32/Core/Src/main.c)

### MPU-9250

The accelerometer responded at `0x68`. Its identity register `0x75` returned `0x71`. We cleared sleep by writing `0x00` to `0x6B` and read the three axes from `0x3B–0x40`. Each axis is a signed 16-bit value, most significant byte first. At ±2 g, the scale is 16,384 counts per g. With the board flat, we measured **34, 15 and 1043 mg** on X, Y and Z.

## TP2 — UART link between the Raspberry Pi and STM32

We set up Raspberry Pi OS Lite on the Pi Zero W and accessed it over SSH after it received an IP address by DHCP. We enabled the GPIO UART and freed it from the serial login console. We checked the Pi UART in loopback with Minicom, then connected it to **USART1** on the STM32.

| Signal | Raspberry Pi Zero W | NUCLEO-F446RE |
| --- | --- | --- |
| Pi TX → STM32 RX | Pin 8, GPIO14 | PA10 / D2 |
| STM32 TX → Pi RX | Pin 10, GPIO15 | PA9 / D8 |
| Common ground | Pin 6, GND | GND |

The link uses **3.3 V logic, 115200 baud, 8N1** and no hardware flow control. On our Pi, `/dev/serial0` points to `/dev/ttyAMA0`.

### Command protocol

The Pi sends one ASCII command and waits for a reply. The STM32 accepts a line ending of CR, LF or CRLF and replies with CRLF. The Python client sends CRLF.

| Command | Example reply | Meaning |
| --- | --- | --- |
| `GET_T` | `T=+25.00_C` | Compensated temperature in degrees Celsius |
| `GET_P` | `P=101330Pa` | Compensated pressure in pascals |
| `SET_K=1234` | `SET_K=OK` | Set K to 12.34. The argument is in hundredths. |
| `GET_K` | `K=12.34000` | Read K. Its value at startup is 1. |
| `GET_A` | `A=308.5000` | Return temperature × K. This example uses 25 °C and K = 12.34. |

We tested the commands manually in Minicom and then ran the Python client on the Pi. The client has a function per command and displays the STM32’s reply. In a hardware test it read **27.04 °C**, **99,433 Pa** and an angle of **27.04** with K = 1.

### Run the Python client

On the Pi, use the system package to install pySerial.

```bash
sudo apt install python3-serial
```

With the client copied to the Pi, close Minicom to free the serial port, then run `python3 tp2_serial.py` from the directory containing the script. Enter a command such as `GET_T` or `SET_K=1234`, and type `q` to quit. [Python client](emb/RaspberryPi/tp2_serial.py)

[TP handout](<TP Bus et Réseaux - TP 1 à 5 _ MOODLE ENSEA.pdf>) · [TP1 progress report](progress/session_1.md) · [TP2 progress report](progress/session_2.md)
