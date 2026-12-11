2.1. BMP280 sensor

We looked up all the register information we needed in the datasheet. 

**I2C address**

The BMP280 uses the 7-bit address `111011X`, where the SDO pin sets the last bit.

- SDO connected to GND gives `0x76` (`1110110`).
- SDO connected to VDDIO gives `0x77` (`1110111`).

Our BMP280 responded at **`0x77`** on the sensor PCB we tested. We pass `0x77U << 1` to the STM32 HAL to leave room for the read/write bit.

---

register `0xD0` "id", contains the chip identification number `chip_id[7:0]` wich is `0x58`

---

**Normal mode :** `Mode[1:0] = 11`
Can be selected using `mode[1:0]` bits in control register `0xF4`

---

**calibration register :** `0xA1...0x88`
register name : `calib25...calib00`

---

| | | |
|---|---|---|
| temp_xlsb | 0xFC | 3:0 |
| tep_lsb | 0xFB | 7:0 |
| temp_msb | 0xFA | 7:0 |

register `0xFA...0xFC` "temp"
contains raw temperature measurement output data `ut[19:0]`

MSB `ut[19:12]`, LSB `ut[11:4]`, XLSB `ut[3:0]`

---

| | |
|---|---|
| press_xlsb | 0xF9 (bit 7, 6, 5, 4) |
| press_lsb | 0xF8 |
| press_msb | 0xF7 |

`up[19:0]`, MSB `up[19:12]`, LSB `up[11:4]`, xlsb `up[3:0]`

---
```c
// Returns temperature in DegC, resolution is 0.01 DegC. Output value of "5123" equals 51.23 DegC.
// t fine carries fine temperature as global value
BMP280 S32_t t_fine;
BMP280_S32_t bmp280_compensate_T_int32 (BMP280_S32_t adc_T)
{
    BMP280_S32_t var1, var2, T;
    var1 =((((adc_T>>3) -((BMP280_S32_t)dig_T1 << 1))) * ((BMP280_S32_t)dig_T2)) >> 11;
    var2 =(((((adc_T>>4) -((BMP280_S32_t)dig_T1)) * ((adc_T>>4) - ((BMP280_S32_t) dig_T1))) >> 12) *
          ((BMP280_S32_t) dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

// Returns pressure in Pa as unsigned 32 bit integer. Output value of "96386" equals 96386 Pa = 963.86 hPa
BMP280_U32_t bmp280_compensate_P_int32 (BMP280_S32_t adc_P)
{
    BMP280_S32_t var1, var2;
    BMP280_U32_t p;
    var1 = (((BMP280_S32_t)t_fine)>>1) - (BMP280_S32_t) 64000;
    var2=(((var1>>2) * (var1>>2)) >> 11 ) * ((BMP280_S32_t)dig_P6) ;
    var2 = var2 + ((var1*((BMP280_S32_t)dig_P5)) << 1) ;
    var2 = (var2>>2)+(((BMP280_S32_t)dig_P4) << 16);
    var1 =(((dig_P3*(((var1>>2) * (var1>>2)) >> 13 )) >> 3) + ((((BMP280_S32_t)dig_P2) * var1)>>1))>>18;
    var1 =((((32768+var1))*((BMP280_S32_t)dig_P1))>>15) ;
    if (var1 == 0)
    {
        return 0; // avoid exception caused by division by zero
    }
    p = (((BMP280_U32_t) (((BMP280_S32_t) 1048576)-adc_P)-(var2>>12) )) *3125;
    if (p < 0x80000000)
    {
        p= (p << 1) /((BMP280_U32_t)var1);
    }
    else
    {
        p = (p/ (BMP280_U32_t)var1) * 2;
    }
    var1 = (((BMP280_S32_t)dig_P9) * ((BMP280_S32_t) (((p>>3) * (p>>3) )>>13)) )>>12;
    var2 =(((BMP280_S32_t) (p>>2)) * ((BMP280_S32_t)dig_P8)) >>13;
    p = (BMP280_U32_t) ((BMP280_S32_t)p + ((var1 + var2 + dig_P7) >> 4));
    return p;
}
​```
