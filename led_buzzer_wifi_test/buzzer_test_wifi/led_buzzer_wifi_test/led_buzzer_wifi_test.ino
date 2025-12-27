/* ESP32 LED/Buzzer Status Display
   Connections:
   - Green LED: P2
   - Red LED: P15
   - Blue LED: P16
   - Buzzer: P17
   - LCD SDA: P21
   - LCD SCL: P22
   - LCD VIN: 5V
   - LCD GND: GND
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <WebServer.h>

#define GREEN_LED 2
#define RED_LED 15
#define BLUE_LED 16
#define BUZZER_PIN 17

LiquidCrystal_I2C lcd(0x27,16,2);

// Wi-Fi credentials
const char* ssid = "Issa";
const char* password = "Password1";

// Web server
WebServer server(80);

// LED/Buzzer status
String currentStatus = "None";
String pastRecords = "";

// Timing variables
unsigned long previousMillis = 0;
const long interval = 5000; // 5 seconds per LED
int ledState = 0; // 0=Green, 1=Red, 2=Blue

// Handle web root page
void handleRoot() {
  String html = "<html><head><title>ESP32 Status</title></head><body>";
  html += "<h1>ESP32 LED/Buzzer Status</h1>";
  html += "<h2>Current: <span id='status'>" + currentStatus + "</span></h2>";
  html += "<h3>Past Records:</h3><ul id='records'>";
  html += pastRecords;
  html += "</ul>";

  html += R"(
<script>
  var evtSource = new EventSource('/events');
  evtSource.onmessage = function(e) {
    document.getElementById('status').innerHTML = e.data;
    var recordsList = document.getElementById('records');
    var newRecord = document.createElement('li');
    newRecord.textContent = e.data;
    recordsList.appendChild(newRecord);
  };
</script>
)";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

// Handle SSE events
void handleEvents() {
  server.sendHeader("Content-Type", "text/event-stream");
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Connection", "keep-alive");
  String data = "data: " + currentStatus + "\n\n";
  server.send(200, "text/event-stream", data);
}

void setup() {
  Serial.begin(115200);

  // Initialize LCD
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("LED/Buzzer Test");

  // Set pins
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Connect Wi-Fi
  WiFi.begin(ssid, password);
  lcd.setCursor(0,1);
  lcd.print("Connecting WiFi");
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("WiFi Connected");
  lcd.setCursor(0,1);
  lcd.print(WiFi.localIP());
  Serial.println("\nWiFi connected!");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  // Web server routes
  server.on("/", handleRoot);
  server.on("/events", handleEvents);
  server.begin();
  Serial.println("Web server started!");
}

void loop() {
  server.handleClient(); // Keep web server responsive

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // Cycle LEDs
    switch (ledState) {
      case 0: // Green
        digitalWrite(GREEN_LED,HIGH);
        digitalWrite(RED_LED,LOW);
        digitalWrite(BLUE_LED,LOW);
        digitalWrite(BUZZER_PIN,LOW);
        currentStatus = "Green ON";
        ledState = 1;
        break;
      case 1: // Red
        digitalWrite(GREEN_LED,LOW);
        digitalWrite(RED_LED,HIGH);
        digitalWrite(BLUE_LED,LOW);
        digitalWrite(BUZZER_PIN,HIGH);
        currentStatus = "Red ON";
        ledState = 2;
        break;
      case 2: // Blue
        digitalWrite(GREEN_LED,LOW);
        digitalWrite(RED_LED,LOW);
        digitalWrite(BLUE_LED,HIGH);
        digitalWrite(BUZZER_PIN,LOW);
        currentStatus = "Blue ON";
        ledState = 0;
        break;
    }

    // Update LCD
    lcd.setCursor(0,1);
    lcd.print("                "); // clear line
    lcd.setCursor(0,1);
    lcd.print(currentStatus);

    // Update Serial Monitor
    Serial.println(currentStatus);

    // Store past records (limit to last 50)
    pastRecords += "<li>" + currentStatus + "</li>";
    if (pastRecords.length() > 3000) { // clear old if too long
      pastRecords = "<li>" + currentStatus + "</li>";
    }
  }
}
