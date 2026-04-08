/*
  Arduino Nano ESP32 - BLE Serial (UART)
  Requires "ArduinoBLE" library.
*/

#include <ArduinoBLE.h>

// Define UUIDs for the UART Service (Nordic Semiconductor standard)
BLEService uartService("6E400001-B5A3-F393-E0A9-E50E24DCCA9E"); 
BLEStringCharacteristic rxCharacteristic("6E400002-B5A3-F393-E0A9-E50E24DCCA9E", BLEWrite, 20); // Phone writes to this
BLEStringCharacteristic txCharacteristic("6E400003-B5A3-F393-E0A9-E50E24DCCA9E", BLERead | BLENotify, 20); // Phone reads this

void setup() {
  Serial.begin(115200);
  while (!Serial); // Wait for computer serial connection

  if (!BLE.begin()) {
    Serial.println("starting BLE failed!");
    while (1);
  }

  // Set the local name the phone will see
  BLE.setLocalName("NanoESP32-UART");
  BLE.setAdvertisedService(uartService);

  // Add characteristics to the service
  uartService.addCharacteristic(rxCharacteristic);
  uartService.addCharacteristic(txCharacteristic);

  // Add service and start advertising
  BLE.addService(uartService);
  BLE.advertise();

  Serial.println("BLE UART Ready. Connect via nRF Connect app.");
}

void loop() {
  BLEDevice central = BLE.central();

  if (central) {
    Serial.print("Connected to phone: ");
    Serial.println(central.address());

    while (central.connected()) {
      // 1. Send data FROM Computer Serial TO Phone
      if (Serial.available()) {
        String input = Serial.readStringUntil('\n');
        input.trim(); // Remove newlines
        txCharacteristic.writeValue(input); // Send to phone
        Serial.print("Sent to phone: ");
        Serial.println(input);
      }

      // 2. Read data FROM Phone TO Computer Serial
      if (rxCharacteristic.written()) {
        String received = rxCharacteristic.value();
        Serial.print("Received from phone: ");
        Serial.println(received);
      }
    }
    Serial.println("Phone disconnected");
  }
}