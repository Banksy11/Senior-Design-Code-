# About the project
In this project, we equip a COTS drone with two atmospheric sensors. The BME688 sensor records temperature, pressure, humidity, and air quality. The SGP30 sensor records the concentration of VOCs and CO2 in the air. We communicate sensor data between the drone and our groundstation using a pair of LoRa transceivers tuned to 915 MHz. The data is received by our groundstation and displayed visually on a computer dashboard. All required code and instructions exist within this repository.


## Data path

Auxiliary sensors --> ESP32-C5 --> LoRa transmitter -----> LoRa receiver --> ESP32-S3 --> computer browser display.
<img width="4608" height="3456" alt="ME74 Wiring Schematic" src="https://github.com/user-attachments/assets/036569df-b8ab-4fa9-beb9-14e22edf9949" />



## ESP32-C5 transmitter code 

Open `c5_transmitter/c5_transmitter.ino` in Arduino IDE and select the XIAO ESP32-C5. 

Required Sensor Wiring
- SDA -> D4/GPIO23
- SCL -> D5/GPIO24

Required LoRa Wiring
- VIN -> 3V3 (NOT 5V)
- GND -> GND
- G0 -> D0/GPIO1
- SCK -> D8/GPIO8;
- MISO -> D9/GPIO9;
- MOSI -> D10/GPIO10
- CS -> D1/GPIO0;
- RST -> D2/GPIO25
  
Arduino Libraries to install thru Library Manager:
- RadioHead (RH_RF95)
- Adafruit BME680 Library
- Adafruit SGP30
- Adafruit Unified Sensor
- Adafruit BusIO

## ESP32-S3 receiver code

Open `s3_receiver/s3_receiver.ino` in Arduino IDE and select the XIAO ESP32-S3. It uses RadioHead and ArduinoJson. It receives the compact LoRa packet and prints expanded newline-delimited JSON to USB serial at a baudrate of 115200. 

Required LoRa Wiring (same physical wiring as ESP32-C5, but diff GPIO names)
- VIN -> 3V3 
- GND -> GND
- G0 -> D0/GPIO1
- SCK -> D8/GPIO7
- MISO -> D9/GPIO8
- MOSI -> D10/GPIO9
- CS -> D1/GPIO2
- RST -> D2/GPIO3
  
Arduino Libraries to install thru Library Manager:
- RadioHead (RH_RF95)
- ArduinoJson 

## Local dashboard on macOS

Open the folder for this repository in terminal. This can be done using the cd command or by dragging and dropping the folder

Once in the folder, run the following command 

```bash
python3 -m pip install -r requirements.txt
```
next run the grounstation python script
```bash
python3 groundstation.py
```
You will be prompted with a list of available ports, copy the port name containing "usb" and paste it after the prompt
```bash
Available serial ports:
  /dev/cu.debug-console - n/a
  /dev/cu.JBLFlip5 - n/a
  /dev/cu.OwnersBeatsSolo - n/a
  /dev/cu.Bluetooth-Incoming-Port - n/a
  /dev/cu.usbmodem101
Enter the S3 serial port: 
```

Finally open http://127.0.0.1:8000 to view the html dashboard. Close Arduino Serial Monitor before running the Python ground station because only one program can own the serial port at a time.

