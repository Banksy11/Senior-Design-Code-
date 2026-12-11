# LoRa Environmental Ground Station — raw BME688 readings

This version removes Bosch BSEC2 entirely. The BME688 reports direct temperature, pressure, relative humidity, and gas-resistance readings. It does not calculate Bosch IAQ, stabilization, or run-in values.

## Data path

BME688 + SGP30 -> XIAO ESP32-C5 -> RFM9x LoRa (915 MHz) -> RFM9x -> XIAO ESP32-S3 -> USB serial -> Python ground station -> browser.

## Arduino libraries

Install these through Arduino Library Manager:
- RadioHead (RH_RF95)
- Adafruit BME680 Library (used as the BME688 sensor driver; no BSEC2)
- Adafruit SGP30
- Adafruit BusIO
- Adafruit Unified Sensor (dependency of Adafruit BME680, if prompted)
- ArduinoJson (for the S3 receiver)

**Do not include `bsec2.h` or a BSEC configuration file.** They are no longer used.

## C5 transmitter

Open `c5_transmitter/c5_transmitter.ino` in Arduino IDE and select the XIAO ESP32-C5. The I2C pins are SDA D4/GPIO23 and SCL D5/GPIO24. The RFM9x wiring remains the same as the previous project:
- VIN -> 3V3 (never 5V); GND -> GND
- G0 -> D0/GPIO1
- SCK -> D8/GPIO8; MISO -> D9/GPIO9; MOSI -> D10/GPIO10
- CS -> D1/GPIO0; RST -> D2/GPIO25

The BME688 is sampled about every 3 seconds. The SGP30 is sampled about once per second. The LoRa packet is sent about every 3 seconds.

## S3 receiver

Open `s3_receiver/s3_receiver.ino` in Arduino IDE and select the XIAO ESP32-S3. It uses RadioHead and ArduinoJson. It receives the compact LoRa packet and prints expanded newline-delimited JSON to USB serial at 115200 baud. The S3 radio wiring is unchanged from the previous project; check the board pinout before wiring if it is not a XIAO ESP32-S3.

## Local dashboard on macOS

From this folder in Terminal:

```bash
python3 -m pip install -r requirements.txt
python3 groundstation.py --port /dev/cu.usbmodem101
```

Replace the serial port with the actual port shown by `ls /dev/cu.*`. Open http://127.0.0.1:8000. Close Arduino Serial Monitor before running the Python ground station because only one program can own the serial port at a time.

## Interpreting readings

- BME688 temperature is the direct driver reading; it is not BSEC heat-compensated output.
- Pressure is reported in hPa, relative humidity in %RH, and gas resistance in kΩ.
- Gas resistance depends on the heater profile, sensor conditioning, and environment. It is useful for observing trends, not as a universal air-quality score.
- No Bosch IAQ score is calculated.
- SGP30 TVOC and eCO2 remain available. eCO2 is an estimate, not a direct CO2 measurement.
- BME688 temperature and humidity are used for SGP30 humidity compensation when a recent BME reading is available.

This is an integration draft and has not been compiled or tested on your physical hardware in this session.
