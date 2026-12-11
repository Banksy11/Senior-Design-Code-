/*
  XIAO ESP32-S3 LoRa receiver -> USB serial JSON bridge
  RFM9x 915 MHz, RadioHead RH_RF95

  XIAO ESP32-S3 pins:
    SCK D8/GPIO7, MISO D9/GPIO8, MOSI D10/GPIO9
    CS D1/GPIO2, RESET D2/GPIO3, G0/IRQ D0/GPIO1

  Receives compact JSON from the C5 and expands it to the full dashboard schema.
  Serial output is one JSON object per line at 115200 baud.
*/
#include <Arduino.h>
#include <SPI.h>
#include <RH_RF95.h>
#include <ArduinoJson.h>

constexpr int RF_CS=2, RF_INT=1, RF_RST=3;
constexpr float RF_FREQ=915.0f;
RH_RF95 rf95(RF_CS,RF_INT);

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(RF_RST,OUTPUT);
  digitalWrite(RF_RST,HIGH);delay(10);
  digitalWrite(RF_RST,LOW);delay(10);
  digitalWrite(RF_RST,HIGH);delay(10);
  SPI.begin(7,8,9,RF_CS);
  if(!rf95.init()) {Serial.println("{\"bridgeError\":\"RFM9x init failed\"}");while(true)delay(1000);}
  if(!rf95.setFrequency(RF_FREQ)) {Serial.println("{\"bridgeError\":\"frequency setup failed\"}");while(true)delay(1000);}
  Serial.println("{\"bridge\":\"ready\",\"frequencyMHz\":915}");
}

void loop() {
  if(!rf95.available()) {delay(2);return;}
  uint8_t buf[RH_RF95_MAX_MESSAGE_LEN+1];
  uint8_t len=RH_RF95_MAX_MESSAGE_LEN;
  if(!rf95.recv(buf,&len)) return;
  buf[len]=0;

  StaticJsonDocument<512> in;
  if(deserializeJson(in,(char*)buf)) {
    Serial.println("{\"bridgeError\":\"invalid LoRa JSON\"}");
    return;
  }
  StaticJsonDocument<768> out;
  out["uptime"]=in["u"] | 0;
  out["bmeReady"]=in["br"] | false;
  out["address"]=in["ad"] | 0;
  out["bsecStatus"]=in["bs"] | 0;
  out["bmeStatus"]=in["ms"] | 0;
  out["bmeSeq"]=in["bq"] | 0;
  out["bmeAge"]=in["ba"] | 999999;
  out["temperature"]=in["t"];
  out["pressure"]=in["p"];
  out["humidity"]=in["h"];
  out["gas"]=in["g"];
  out["iaq"]=in["i"];
  out["accuracy"]=in["a"] | 0;
  out["stabilized"]=in["st"] | false;
  out["runIn"]=in["ri"] | false;
  out["sgpReady"]=in["sr"] | false;
  out["sgpSeq"]=in["sq"] | 0;
  out["sgpAge"]=in["sa"] | 999999;
  out["sgpWarmup"]=in["sw"] | true;
  out["tvoc"]=in["v"] | 0;
  out["eco2"]=in["c"] | 0;
  out["humidityComp"]=in["hc"] | false;
  out["sgpErrors"]=in["se"] | 0;
  serializeJson(out,Serial);
  Serial.println();
}
