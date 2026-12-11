/*
  XIAO ESP32-C5 environmental telemetry transmitter
  Sensors: BME688 (raw sensor readings via Adafruit_BME680) + SGP30
  Radio: RFM95/RFM9x, 915 MHz, RadioHead RH_RF95

  BSEC2 has been removed. No Bosch IAQ algorithm or BSEC configuration file
  is required. The BME688 driver still performs the sensor's required
  measurement/calibration compensation and exposes temperature, pressure,
  humidity, and gas resistance. No Bosch IAQ score is calculated.

  XIAO ESP32-C5 pins:
    Sensors I2C: D4/SDA=GPIO23, D5/SCL=GPIO24
    RFM9x: SCK D8/GPIO8, MISO D9/GPIO9, MOSI D10/GPIO10
           CS D1/GPIO0, RESET D2/GPIO25, G0/IRQ D0/GPIO1
*/
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <RH_RF95.h>
#include <Adafruit_BME680.h>
#include <Adafruit_SGP30.h>
#include <math.h>

constexpr int SDA_PIN=23, SCL_PIN=24;
constexpr int RF_CS=0, RF_INT=1, RF_RST=25;
constexpr float RF_FREQ=915.0f;
constexpr float TEMP_OFFSET_C=0.0f; // Optional calibration offset.
constexpr uint32_t BME_INTERVAL_MS=3000;

RH_RF95 rf95(RF_CS, RF_INT);
Adafruit_BME680 bme;
Adafruit_SGP30 sgp;

struct Telemetry {
  bool bmeReady=false, sgpReady=false, humidityComp=false;
  uint8_t address=0;
  float temperature=NAN, pressure=NAN, humidity=NAN, gas=NAN;
  uint16_t tvoc=0, eco2=0;
  uint32_t bmeSeq=0, bmeMs=0, sgpSeq=0, sgpMs=0, sgpStart=0, sgpErrors=0;
} v;

uint32_t lastSgp=0, lastBme=0, lastTx=0;

bool present(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission()==0;
}

void initSensors() {
  Wire.begin(SDA_PIN,SCL_PIN,100000);
  Wire.setTimeOut(50);
  delay(100);

  for(int retry=0;retry<3 && !v.address;++retry) {
    if(present(0x77)) v.address=0x77;
    else if(present(0x76)) v.address=0x76;
    else delay(100);
  }

  Serial.printf("BME688 I2C address: 0x%02X\n",v.address);
  if(v.address && bme.begin(v.address)) {
    bme.setTemperatureOversampling(BME680_OS_8X);
    bme.setHumidityOversampling(BME680_OS_2X);
    bme.setPressureOversampling(BME680_OS_4X);
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
    // Heater is needed for the BME688 gas-resistance measurement.
    bme.setGasHeater(320,150);
    v.bmeReady=true;
  }

  v.sgpReady=present(0x58) && sgp.begin(&Wire);
  v.sgpStart=millis();
  lastBme=millis()-BME_INTERVAL_MS; // Take the first BME reading immediately.
  Serial.printf("BME688 ready=%d; SGP30 ready=%d\n",v.bmeReady,v.sgpReady);
}

String fnum(float x, uint8_t decimals=2) {
  if(!isfinite(x)) return String("null");
  return String(x,(unsigned int)decimals);
}

// Short keys keep the LoRa payload below RadioHead's 251-byte packet limit.
// The S3 expands these keys into the full dashboard JSON schema.
String makePacket() {
  uint32_t now=millis();
  String j; j.reserve(200);
  j="{\"u\":"+String(now);
  j+=",\"br\":"+String(v.bmeReady?"true":"false");
  j+=",\"ad\":"+String(v.address);
  j+=",\"bq\":"+String(v.bmeSeq)+",\"ba\":"+String((uint32_t)(now-v.bmeMs));
  j+=",\"t\":"+fnum(v.temperature)+",\"p\":"+fnum(v.pressure);
  j+=",\"h\":"+fnum(v.humidity)+",\"g\":"+fnum(v.gas);
  // IAQ is intentionally null: this firmware does not run Bosch BSEC2.
  j+=",\"i\":null,\"a\":0,\"st\":false,\"ri\":false";
  j+=",\"sr\":"+String(v.sgpReady?"true":"false");
  j+=",\"sq\":"+String(v.sgpSeq)+",\"sa\":"+String((uint32_t)(now-v.sgpMs));
  j+=",\"sw\":"+String((uint32_t)(now-v.sgpStart)<15000?"true":"false");
  j+=",\"v\":"+String(v.tvoc)+",\"c\":"+String(v.eco2);
  j+=",\"hc\":"+String(v.humidityComp?"true":"false");
  j+=",\"se\":"+String(v.sgpErrors)+"}";
  return j;
}

void updateBME() {
  uint32_t now=millis();
  if(!v.bmeReady || (uint32_t)(now-lastBme)<BME_INTERVAL_MS) return;
  lastBme=now;
  if(bme.performReading()) {
    // These are direct BME688 driver readings, not BSEC heat-compensated outputs.
    v.temperature=bme.temperature+TEMP_OFFSET_C;
    v.pressure=bme.pressure/100.0f;       // Pa -> hPa
    v.humidity=bme.humidity;              // % RH
    v.gas=bme.gas_resistance/1000.0f;     // ohms -> kOhms
    v.bmeMs=millis();
    ++v.bmeSeq;
  } else {
    Serial.println("BME688 measurement failed");
  }
}

void updateSGP() {
  uint32_t now=millis();
  if(!v.sgpReady || (uint32_t)(now-lastSgp)<1000) return;
  lastSgp=now;
  bool fresh=v.bmeSeq && (uint32_t)(now-v.bmeMs)<10000;
  bool compensated=false;
  if(fresh && isfinite(v.temperature) && isfinite(v.humidity)) {
    float t=v.temperature, rh=constrain(v.humidity,0.0f,100.0f);
    float ah=216.7f*((rh/100.0f)*6.112f*expf(17.62f*t/(243.12f+t)))/(273.15f+t);
    compensated=sgp.setHumidity((uint32_t)constrain(ah*1000.0f,0.0f,256000.0f));
  } else {
    sgp.setHumidity(0);
  }
  bool ok=sgp.IAQmeasure();
  v.humidityComp=compensated;
  if(ok) {
    v.tvoc=sgp.TVOC;
    v.eco2=sgp.eCO2;
    v.sgpMs=millis();
    ++v.sgpSeq;
  } else {
    ++v.sgpErrors;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(RF_RST,OUTPUT);
  digitalWrite(RF_RST,HIGH); delay(10);
  digitalWrite(RF_RST,LOW); delay(10);
  digitalWrite(RF_RST,HIGH); delay(10);

  SPI.begin(8,9,10,RF_CS);
  if(!rf95.init()) {
    Serial.println("ERROR: RFM9x init failed");
    while(true) delay(1000);
  }
  if(!rf95.setFrequency(RF_FREQ)) {
    Serial.println("ERROR: LoRa frequency setup failed");
    while(true) delay(1000);
  }
  rf95.setTxPower(13,false);
  Serial.println("RFM9x transmitter ready at 915 MHz");

  initSensors();
  Serial.println("C5 raw-sensor + LoRa transmitter started");
}

void loop() {
  updateBME();
  updateSGP();
  uint32_t now=millis();
  if((uint32_t)(now-lastTx)>=3000) {
    lastTx=now;
    String packet=makePacket();
    if(packet.length()<=RH_RF95_MAX_MESSAGE_LEN) {
      rf95.send((uint8_t*)packet.c_str(),packet.length());
      rf95.waitPacketSent();
      Serial.printf("LoRa TX %u bytes\n",(unsigned)packet.length());
    } else {
      Serial.printf("ERROR: packet too large (%u)\n",(unsigned)packet.length());
    }
  }
  delay(5);
}
