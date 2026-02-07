/*
  Combined: WiFi + BLE + Soil Sensor (Moisture & Temp) + pH - updated by JM 02/07
*/

#include <WiFi.h>
#include <ArduinoBLE.h>
#include <Arduino.h>
#include <EEPROM.h>
#include "DFRobot_PH.h"
#undef pinMode
#undef digitalWrite
#undef digitalRead
#undef analogRead
#undef analogWrite
#undef touchRead
#include "Adafruit_seesaw.h"

const char *ssid = "NanoESP32-AP";  
const char *password = "12345678";  
WiFiServer server(80);

BLEService uartService("6E400001-B5A3-F393-E0A9-E50E24DCCA9E"); 
BLEStringCharacteristic rxCharacteristic("6E400002-B5A3-F393-E0A9-E50E24DCCA9E", BLEWrite, 20);
BLEStringCharacteristic txCharacteristic("6E400003-B5A3-F393-E0A9-E50E24DCCA9E", BLERead | BLENotify, 20);

Adafruit_seesaw ss;

#define PH_PIN A1
float voltage, phValue, temperature = 25;
uint16_t moisture = 0; 
DFRobot_PH ph;


unsigned long lastSensorRead = 0;
const long sensorInterval = 1000; 

void setup() {
  Serial.begin(115200);
  EEPROM.begin(64); 
  ph.begin();
  analogReadResolution(12);


  if (!ss.begin(0x36)) {
    Serial.println("ERROR! seesaw not found");
  } else {
    Serial.print("seesaw started! version: ");
    Serial.println(ss.getVersion(), HEX);
  }


  WiFi.softAP(ssid, password);
  Serial.print("AP Started. IP: http://");
  Serial.println(WiFi.softAPIP());
  server.begin();


  if (!BLE.begin()) {
    Serial.println("starting BLE failed!");
    while (1);
  }
  BLE.setLocalName("NanoESP32-Garden");
  BLE.setAdvertisedService(uartService);
  uartService.addCharacteristic(rxCharacteristic);
  uartService.addCharacteristic(txCharacteristic);
  BLE.addService(uartService);
  BLE.advertise();
}

void loop() {

  if (millis() - lastSensorRead >= sensorInterval) {
    lastSensorRead = millis();

    float readTemp = ss.getTemp();
    if (readTemp > -100 && readTemp < 100) { 
        temperature = readTemp; 
    }
    moisture = ss.touchRead(0);


    voltage = analogRead(PH_PIN) / 4095.0 * 3300; 

    phValue = ph.readPH(voltage, temperature);

    Serial.print("Temp: "); Serial.print(temperature, 1); Serial.print("C | ");
    Serial.print("Moisture: "); Serial.print(moisture); Serial.print(" | ");
    Serial.print("pH: "); Serial.println(phValue, 2);
  }
  
  ph.calibration(voltage, temperature);

  WiFiClient client = server.available(); 
  if (client) {
    String currentLine = "";
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        if (c == '\n') {
          if (currentLine.length() == 0) {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();
            
            client.print("<h1>Garden Monitor</h1>");
            client.print("<p>Temp: <b>" + String(temperature) + " C</b></p>");
            client.print("<p>Moisture: <b>" + String(moisture) + "</b> (Capacitive)</p>");
            client.print("<p>pH Level: <b>" + String(phValue) + "</b></p>");
            client.print("<br><a href=\"/\"><button>Refresh Data</button></a>");
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') currentLine += c;
      }
    }
    client.stop();
  }

  BLEDevice central = BLE.central();
  if (central && central.connected()) {

  }
}