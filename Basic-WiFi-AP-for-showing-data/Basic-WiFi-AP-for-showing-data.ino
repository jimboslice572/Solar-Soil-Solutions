/*
  Arduino Nano ESP32 - WiFi Access Point Web Server
  No extra libraries needed (uses standard WiFi.h).
*/

#include <WiFi.h>

const char *ssid = "NanoESP32-AP";  // Name of the WiFi network
const char *password = "12345678";  // Password (min 8 chars)

WiFiServer server(80);

void setup() {
  Serial.begin(115200);
  
  // Start Access Point
  Serial.println("Starting Access Point...");
  WiFi.softAP(ssid, password);
  
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP Started. Connect your phone to: ");
  Serial.println(ssid);
  Serial.print("Then open browser to: http://");
  Serial.println(IP);

  server.begin();
}

void loop() {
  WiFiClient client = server.available();   // Listen for incoming clients

  if (client) {                             // If a new client connects
    Serial.println("New Client Connected.");
    String currentLine = "";                // Store the incoming data
    
    while (client.connected()) {            // Loop while connected
      if (client.available()) {             // If there's bytes to read
        char c = client.read();             
        if (c == '\n') {                    // If the byte is a newline character

          // If the current line is blank, you got two newlines in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();

            // The Web Page Content
            client.print("<h1>Nano ESP32 Output</h1>");
            client.print("<p>System Status: <b>Online</b></p>");
            client.print("<p>Uptime: " + String(millis()/1000) + " seconds</p>");
            client.print("<p>Analog Read (A0): " + String(analogRead(A0)) + "</p>");
            
            // Add a refresh button
            client.print("<br><a href=\"/\"><button>Refresh Data</button></a>");
            
            // Break out of the while loop
            break;
          } else {    // New line, clear currentLine
            currentLine = "";
          }
        } else if (c != '\r') {  // If you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }
      }
    }
    // Close the connection:
    client.stop();
    Serial.println("Client Disconnected.");
  }
}