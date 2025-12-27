// ------------------ ESP32 CONNECTIONS ------------------
// RFID MFRC522
// SDA/SS   -> GPIO 5
// SCK      -> GPIO 18
// MOSI     -> GPIO 23
// MISO     -> GPIO 19
// RST      -> GPIO 4
// 3.3V     -> 3.3V
// GND      -> GND
//
// LEDs & Buzzer
// GREEN_LED -> GPIO 2
// RED_LED   -> GPIO 15
// BLUE_LED  -> GPIO 16
// BUZZER    -> GPIO 17
//
// LCD I2C
// SDA -> GPIO 21
// SCL -> GPIO 22
// VIN -> 5V
// GND -> GND
// ------------------------------------------------------


#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <vector>

// ----------- RFID Setup ----------------
#define RST_PIN 4
#define SS_PIN 5
MFRC522 mfrc522(SS_PIN, RST_PIN);

// ----------- LED/Buzzer Setup ----------
#define GREEN_LED 2
#define RED_LED 15
#define BLUE_LED 16
#define BUZZER_PIN 17

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ----------- Wi-Fi Setup ----------------
const char* ssid = "Issa";
const char* password = "Password1";

// ----------- Web Server Setup ----------
WebServer server(80);

// ----------- Status Tracking -----------
String currentStatus = "None";
String pastRecords = "";

// ----------- Timer for authorized users display -----------
unsigned long displayTimestamp = 0;
const unsigned long displayDuration = 10000; // 10 seconds
String displayStatus = "";

// ----------- Event Queue for web updates ----------
std::vector<String> eventQueue;

// ----------- RFID-to-Name Mapping ----------
struct User {
  String uid;
  String name;
};

User users[] = {
  {"D7DAE453", "Meat"},
  {"202E75D5", "Issa"},
  {"3933427", "Hyvone"}
};

// ----------- Functions -----------------
String getUserName(String uid) {
  for(int i=0; i<sizeof(users)/sizeof(users[0]); i++){
    if(uid.equalsIgnoreCase(users[i].uid)) return users[i].name;
  }
  return "Intruder Detected";
}

// Web page
void handleRoot() {
  String html = "<html><head><title>ESP32 RFID Status</title></head><body>";
  html += "<h1>ESP32 RFID/LED/Buzzer Status</h1>";
  html += "<h2>Current: <span id='status'>" + currentStatus + "</span></h2>";
  html += "<h3>Past Records:</h3><ul id='records'>" + pastRecords + "</ul>";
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

// EventSource sends all new events
void handleEvents() {
  server.sendHeader("Content-Type", "text/event-stream");
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Connection", "keep-alive");

  // Send all queued events
  for(String eventData : eventQueue){
    server.send(200, "text/event-stream", "data: " + eventData + "\n\n");
  }
  eventQueue.clear(); // Clear after sending
}

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("RFID/LED Test");

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  SPI.begin();
  mfrc522.PCD_Init();

  WiFi.begin(ssid, password);
  lcd.setCursor(0,1);
  lcd.print("Connecting WiFi...");
  while(WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("WiFi Connected");
  lcd.setCursor(0,1);
  lcd.print(WiFi.localIP());
  Serial.println("\nWiFi connected: " + WiFi.localIP().toString());

  server.on("/", handleRoot);
  server.on("/events", handleEvents);
  server.begin();
}

void loop() {
  server.handleClient();

  unsigned long currentMillis = millis();

  // Check RFID
  if(mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()){
    String uidStr = "";
    for(byte i=0; i<mfrc522.uid.size; i++){
      uidStr += String(mfrc522.uid.uidByte[i], HEX);
    }
    uidStr.toUpperCase();
    String name = getUserName(uidStr);

    String message = "RFID UID: " + uidStr + " -> " + name;

    // Serial monitor
    Serial.println(message);

    // Add to event queue for web
    eventQueue.push_back(message);

    // Update currentStatus and pastRecords
    currentStatus = message;
    pastRecords += "<li>" + message + "</li>";
    if(pastRecords.length() > 3000) pastRecords = "<li>" + message + "</li>";

    // Update displayStatus for LCD/LED
    displayStatus = name;
    displayTimestamp = currentMillis;

    // Update LCD
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("UID:");
    lcd.setCursor(0,1);
    lcd.print(displayStatus);

    // LED/Buzzer
    if(name == "Meat"){
      digitalWrite(BLUE_LED,HIGH);
      digitalWrite(GREEN_LED,LOW);
      digitalWrite(RED_LED,LOW);
      digitalWrite(BUZZER_PIN,LOW);
    } else if(name == "Issa" || name == "Hyvone"){
      digitalWrite(GREEN_LED,HIGH);
      digitalWrite(BLUE_LED,LOW);
      digitalWrite(RED_LED,LOW);
      digitalWrite(BUZZER_PIN,LOW);
    } else {
      digitalWrite(RED_LED,HIGH);
      digitalWrite(BLUE_LED,LOW);
      digitalWrite(GREEN_LED,LOW);
      digitalWrite(BUZZER_PIN,HIGH);
    }

    delay(200); // small debounce
  }

  // Turn off LEDs/LCD for authorized users after 10s
  if(displayStatus != "Intruder Detected" && displayStatus != "" &&
     currentMillis - displayTimestamp > displayDuration){
    digitalWrite(GREEN_LED,LOW);
    digitalWrite(BLUE_LED,LOW);
    digitalWrite(RED_LED,LOW);
    digitalWrite(BUZZER_PIN,LOW);
    lcd.clear();
    displayStatus = "";
  }
}
