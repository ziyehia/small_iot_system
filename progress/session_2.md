# Session 2 — STM32–Raspberry Pi UART

Salim and Yehia · 18 December 2026 · TP2, sections 3.1–3.3

## Preparing the Raspberry Pi

We set up Raspberry Pi OS Lite on a Raspberry Pi Zero W and accessed it from the PC over SSH. The Wi-Fi network assigned the Pi an IP address through DHCP. We enabled the UART on the GPIO header and freed it from the serial login console.

## Checking the serial link

We used Minicom on the Pi to test the GPIO UART in loopback. Connecting its TX to its RX makes each transmitted character come back through the hardware. With local echo disabled, a character on screen comes from the receive side.

We then connected the Pi to USART1 on the STM32. Both ends used **115200 baud, 8N1** (eight data bits, no parity and one stop bit), with hardware flow control disabled. The UART signals use 3.3 V logic and a common ground.

| Signal | Raspberry Pi Zero W | STM32 NUCLEO-F446RE |
| --- | --- | --- |
| Pi → STM32 | Pin 8, GPIO14 (TX) | PA10 / D2 (RX) |
| STM32 → Pi | Pin 10, GPIO15 (RX) | PA9 / D8 (TX) |
| Ground | Pin 6 (GND) | GND |

## Sending commands from Minicom and Python

We tested the request–response protocol manually in Minicom, then wrote a Python 3 client using pySerial. The script has one function per command. It sends a line of ASCII text and waits for one reply before sending another. A timeout lets the script recover control if the reply is missing or incomplete.

We used `GET_T` and `GET_P` to read compensated BMP280 measurements. `SET_K=1234` sets K to 12.34 because the argument is in hundredths, and `GET_K` reads it back. `GET_A` returns the angle calculated by multiplying temperature by K. In one Python test, the STM32 returned **27.04 °C** and **99,433 Pa**. With K set to 1, the reported angle was **27.04**.
