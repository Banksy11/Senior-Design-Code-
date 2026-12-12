# About the project
In this project, we equip a COTS drone with temperature, pressure, humidity, and air quality sensors. We communicate data between the drone and our groundstation using a pair of LoRa transceivers tuned to 915 MHz. The data is received by our groundstation and displayed visualy on a computer dashboard. All required code and instructions exist within this repository.


## Data path

sensors --> ESP32-C5 --> LoRa transmitter --> LoRa receiver --> ESP32-S3 --> computer browser display.

## Arduino libraries

Install these through Arduino Library Manager:
- RadioHead (RH_RF95)
- Adafruit BusIO
- ArduinoJson (for the S3 receiver)


## ESP32-C5 transmitter code 

Open `c5_transmitter/c5_transmitter.ino` in Arduino IDE and select the XIAO ESP32-C5. The I2C pins are SDA D4/GPIO23 and SCL D5/GPIO24. The RFM9x wiring is explained below:
- VIN -> 3V3 (never 5V); GND -> GND
- G0 -> D0/GPIO1
- SCK -> D8/GPIO8;
- MISO -> D9/GPIO9;
- MOSI -> D10/GPIO10
- CS -> D1/GPIO0;
- RST -> D2/GPIO25
Arduino Libraries to install
- RadioHead (RH_RF95)
- Adafruit BME680 Library
- Adafruit SGP30
- Adafruit Unified Sensor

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


