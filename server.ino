#include <WiFi.h>
#include <SPI.h>
#include <LoRa.h>
#include <HTTPClient.h>

// WiFi Credentials
const char* ssid = ""; 
const char* password = ""; 

// ThingSpeak API
const char* server = "http://api.thingspeak.com/update";
String apiKey = "";  

// LoRa Module Pins
#define SS 5
#define RST 14
#define DIO0 26

// GSM Modul on Serial2
#define GSM_RX 16
#define GSM_TX 17
HardwareSerial gsmSerial(2);

// Alert Phone Number
const String phoneNumber = "";  // 🔔 Replace with your actual number

void setup() {
    Serial.begin(115200);
    
    // Start GSM Serial
    gsmSerial.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
    delay(1000);
    sendAT("AT");         
    sendAT("AT+CMGF=1");  // Set SMS text mode

    // Connect to WiFi
    Serial.print("🌐 Connecting to WiFi...");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
    }
    Serial.println("\n✅ WiFi Connected!");

    // Initialize LoRa
    Serial.print("📡 Starting LoRa...");
    LoRa.setPins(SS, RST, DIO0);
    if (!LoRa.begin(865E6)) {
        Serial.println("❌ LoRa Initialization Failed!");
        while (1);
    }
    Serial.println("✅ LoRa Initialized Successfully!");
}

void loop() {
    int packetSize = LoRa.parsePacket();
    if (packetSize) {
        String message = "";
        while (LoRa.available()) {
            message += (char)LoRa.read();
        }

        Serial.println("📩 Received: " + message);

        // Extract Data
        String node, temp, hum, gas, flame, fire, lat, lon;
        int c1 = message.indexOf(",");
        int c2 = message.indexOf(",", c1 + 1);
        int c3 = message.indexOf(",", c2 + 1);
        int c4 = message.indexOf(",", c3 + 1);
        int c5 = message.indexOf(",", c4 + 1);
        int c6 = message.indexOf(",", c5 + 1);
        int c7 = message.indexOf(",", c6 + 1);

        node  = message.substring(0, c1);
        temp  = message.substring(c1 + 1, c2);
        hum   = message.substring(c2 + 1, c3);
        gas   = message.substring(c3 + 1, c4);
        flame = message.substring(c4 + 1, c5);
        fire  = message.substring(c5 + 1, c6);
        lat   = message.substring(c6 + 1, c7);
        lon   = message.substring(c7 + 1);

        // Print Debug
        Serial.print("🌡 Temp: "); Serial.print(temp);
        Serial.print(" | 💧 Hum: "); Serial.print(hum);
        Serial.print(" | 🛢 Gas: "); Serial.print(gas);
        Serial.print(" | 🔥 Flame: "); Serial.print(flame);
        Serial.print(" | 🚨 Fire: "); Serial.print(fire);
        Serial.print(" | 📍 Lat: "); Serial.print(lat);
        Serial.print(" | Lon: "); Serial.println(lon);

        // Upload to ThingSpeak
        String url = String(server) + "?api_key=" + apiKey +
                     "&field1=" + temp + "&field2=" + hum +
                     "&field3=" + gas + "&field4=" + flame;

        HTTPClient http;
        http.begin(url);
        int httpResponseCode = http.GET();
        http.end();
        Serial.print("📤 ThingSpeak Response: ");
        Serial.println(httpResponseCode);

        // Send Alert if fire Detected
        if (fire == "FIRE" && lat != "NO FIX") 
        {
            Serial.print("Sending SMS");
            String sms = "🚨 FIRE ALERT!\nTemp: " + temp + "°C\nGas: " + gas + "%\n" +
                         "Location: https://maps.google.com/?q=" + lat + "," + lon;
            sendSMS(sms);
        }
    }
}

// Send basic AT command and print response
void sendAT(String cmd) {
    gsmSerial.println(cmd);
    delay(300);
    while (gsmSerial.available()) {
        Serial.write(gsmSerial.read());
    }
}

// Function to send SMS
void sendSMS(String msg) {
    Serial.println("📨 Sending SMS Alert...");
    gsmSerial.println("AT+CMGF=1");              
    delay(200);
    gsmSerial.print("AT+CMGS=\"");
    gsmSerial.print(phoneNumber);
    gsmSerial.println("\"");
    delay(200);
    gsmSerial.print(msg);
    delay(200);
    gsmSerial.write(26);  // ASCII code for CTRL+Z to send
    delay(5000);
    Serial.println("✅ SMS Sent!");
}