/*
  Combined: WiFi + BLE + Soil Sensor + Custom pH Math
*/

#include <WiFi.h>
#include <ArduinoBLE.h>
#include <Arduino.h>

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
#define PH_PIN 1
float voltage, phValue, temperature = 25.0;
uint16_t moisture = 0;

float voltageAtPH7 = 1150.0; 
float voltageAtPH4 = 914.67; 

unsigned long lastSensorRead = 0;
const long sensorInterval = 2000; 

const int HISTORY_SIZE = 20; 
float tempHistory[HISTORY_SIZE];
uint16_t moistHistory[HISTORY_SIZE];
float phHistory[HISTORY_SIZE];
unsigned long timeHistory[HISTORY_SIZE]; 
int histIndex = 0;
bool histWrapped = false; 

void setup() {
  Serial.begin(115200);
  
  analogReadResolution(12);

  if (!ss.begin(0x36)) {
    Serial.println("ERROR! seesaw not found");
  }

  WiFi.softAP(ssid, password);
  server.begin();

  if (BLE.begin()) {
    BLE.setLocalName("NanoESP32-Garden");
    BLE.setAdvertisedService(uartService);
    uartService.addCharacteristic(rxCharacteristic);
    uartService.addCharacteristic(txCharacteristic);
    BLE.addService(uartService);
    BLE.advertise();
  }
}

void loop() {
  if (millis() - lastSensorRead >= sensorInterval || lastSensorRead == 0) {
    lastSensorRead = millis();
    
    float readTemp = ss.getTemp();
    if (readTemp > -100 && readTemp < 100) temperature = readTemp; 
    moisture = ss.touchRead(0);
    
    float totalVoltage = 0;
    for (int i = 0; i < 20; i++) {
      totalVoltage += (analogRead(PH_PIN) / 4095.0 * 3300.0);
      delay(10); 
    }
    voltage = totalVoltage / 20.0; 
    
    // Calculate Custom pH Math
    float slope = (4.0 - 7.0) / (voltageAtPH4 - voltageAtPH7);
    float intercept = 7.0 - (slope * voltageAtPH7);
    phValue = (slope * voltage) + intercept;

    // Save to History Arrays
    tempHistory[histIndex] = temperature;
    moistHistory[histIndex] = moisture;
    phHistory[histIndex] = phValue;
    timeHistory[histIndex] = millis() / 60000; 

    histIndex++;
    if (histIndex >= HISTORY_SIZE) {
      histIndex = 0;
      histWrapped = true;
    }
    
    // Print to Serial for debugging
    Serial.print("Temp: "); Serial.print(temperature, 1); Serial.print("C | ");
    Serial.print("Moisture: "); Serial.print(moisture); Serial.print(" | ");
    Serial.print("Voltage: "); Serial.print(voltage, 1); Serial.print("mV | ");
    Serial.print("pH: "); Serial.println(phValue, 2);
  }
  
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
            
            client.print("<style>body{font-family:Arial; padding:20px;} table {border-collapse: collapse; width: 100%; max-width:600px;} th, td {border: 1px solid #ddd; padding: 8px; text-align: center;} th {background-color: #f2f2f2;}</style>");
            
            client.print("<h1>Garden Monitor</h1>");
            client.print("<h3>Current Status</h3>");
            client.print("<p>Temp: <b>" + String(temperature, 1) + " &deg;C</b></p>");
            client.print("<p>Moisture: <b>" + String(moisture) + "</b></p>");
            client.print("<p>pH Level: <b>" + String(phValue, 2) + "</b></p>");
            client.print("<br><a href=\"/\"><button style=\"padding:10px 20px; font-size:16px; cursor:pointer;\">Refresh Data</button></a><hr>");

            client.print("<h3>Data History</h3>");
            client.print("<table><tr><th>Uptime (Min)</th><th>Temp (&deg;C)</th><th>Moisture</th><th>pH</th></tr>");

            int count = histWrapped ? HISTORY_SIZE : histIndex;
            int startIdx = histWrapped ? histIndex : 0;
            
            for (int i = count - 1; i >= 0; i--) { 
              int idx = (startIdx + i) % HISTORY_SIZE;
              client.print("<tr><td>" + String(timeHistory[idx]) + "</td>");
              client.print("<td>" + String(tempHistory[idx], 1) + "</td>");
              client.print("<td>" + String(moistHistory[idx]) + "</td>");
              client.print("<td>" + String(phHistory[idx], 2) + "</td></tr>");
            }
            client.print("</table>");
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
     if (rxCharacteristic.written()) {
        String received = rxCharacteristic.value();
     }
  }
}
