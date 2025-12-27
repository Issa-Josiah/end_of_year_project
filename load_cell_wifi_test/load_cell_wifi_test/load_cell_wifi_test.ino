// ------------------ ESP32 CONNECTIONS ------------------
//
// HX711
// DT   -> GPIO 32
// SCK  -> GPIO 33
// VCC  -> 3.3V
// GND  -> GND
//
// LCD I2C
// SDA -> GPIO 21
// SCL -> GPIO 22
//
// RFID MFRC522
// SDA/SS -> GPIO 5
// SCK    -> GPIO 18
// MOSI   -> GPIO 23
// MISO   -> GPIO 19
// RST    -> GPIO 4
//
// LEDs & Buzzer
// GREEN -> GPIO 2
// RED   -> GPIO 15
// BLUE  -> GPIO 16
// BUZZER-> GPIO 17
// ------------------------------------------------------

#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "HX711.h"
#include <vector>

// ---------------- RFID ----------------
#define RST_PIN 4
#define SS_PIN  5
MFRC522 mfrc522(SS_PIN, RST_PIN);

// ---------------- HX711 ----------------
#define DOUT 32
#define CLK  33
#define CALIBRATION_FACTOR 42300.0

HX711 scale;
bool weighingEnabled = false;

// Delta weighing variables
float lastWeight = 0.0;
float totalWeight = 0.0;
const float weightThreshold = 0.05;   // 50g noise filter

// ---------------- LEDs & Buzzer ----------------
#define GREEN_LED 2
#define RED_LED   15
#define BLUE_LED  16
#define BUZZER    17

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- WiFi & Server ----------------
const char* ssid = "Issa";
const char* password = "Password1";
WebServer server(80);

// ---------------- Web Events ----------------
std::vector<String> eventQueue;

// ---------------- Users ----------------
struct User {
  String uid;
  String name;
};

User users[] = {
  {"D7DAE453", "Meat"},
  {"202E75D5", "Issa"},
  {"3933427",  "Hyvone"}
};

String getUserName(String uid) {
  for (auto &u : users) {
    if (uid.equalsIgnoreCase(u.uid)) return u.name;
  }
  return "Intruder Detected";
}

// ---------------- Web Pages ----------------
void handleRoot() {
  String html =
    "<h1>ESP32 RFID & Weight System</h1>"
    "<h2>Live Events</h2>"
    "<ul id='log'></ul>"
    "<script>"
    "var e=new EventSource('/events');"
    "e.onmessage=function(x){"
    "var li=document.createElement('li');"
    "li.innerText=x.data;"
    "document.getElementById('log').appendChild(li);"
    "};</script>";
  server.send(200, "text/html", html);
}

void handleEvents() {
  server.sendHeader("Content-Type", "text/event-stream");
  server.sendHeader("Cache-Control", "no-cache");
  for (String e : eventQueue) {
    server.send(200, "text/event-stream", "data: " + e + "\n\n");
  }
  eventQueue.clear();
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  SPI.begin();
  mfrc522.PCD_Init();

  // HX711
  scale.begin(DOUT, CLK);
  scale.set_scale(CALIBRATION_FACTOR);
  scale.tare();
  scale.power_down();

  // WiFi
  WiFi.begin(ssid, password);
  lcd.print("Connecting WiFi");

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  IPAddress ip = WiFi.localIP();
  Serial.println("\nConnected!");
  Serial.print("ESP32 IP: ");
  Serial.println(ip);

  lcd.clear();
  lcd.print("IP Address:");
  lcd.setCursor(0,1);
  lcd.print(ip);
  delay(4000);
  lcd.clear();

  server.on("/", handleRoot);
  server.on("/events", handleEvents);
  server.begin();
}

// ---------------- LOOP ----------------
void loop() {
  server.handleClient();

  // -------- RFID --------
  if (mfrc522.PICC_IsNewCardPresent() &&
      mfrc522.PICC_ReadCardSerial()) {

    String uid = "";
    for (byte i = 0; i < mfrc522.uid.size; i++)
      uid += String(mfrc522.uid.uidByte[i], HEX);
    uid.toUpperCase();

    String name = getUserName(uid);
    String msg = "RFID UID: " + uid + " -> " + name;

    Serial.println(msg);
    eventQueue.push_back(msg);

    lcd.clear();

    // -------- MEAT --------
    if (name == "Meat") {
      weighingEnabled = true;
      scale.power_up();

      lastWeight = scale.get_units(20);
      totalWeight = lastWeight;

      digitalWrite(BLUE_LED, HIGH);
      digitalWrite(GREEN_LED, LOW);
      digitalWrite(RED_LED, LOW);
      digitalWrite(BUZZER, LOW);

      lcd.print("Meat Detected");
    }
    // -------- PEOPLE / INTRUDER --------
    else {
      weighingEnabled = false;
      scale.power_down();

      lcd.print(name);

      digitalWrite(BLUE_LED, LOW);
      digitalWrite(GREEN_LED, name != "Intruder Detected");
      digitalWrite(RED_LED, name == "Intruder Detected");
      digitalWrite(BUZZER, name == "Intruder Detected");
    }

    delay(300);
  }

  // -------- DELTA WEIGHING --------
  if (weighingEnabled && scale.is_ready()) {
    float currentWeight = scale.get_units(20);
    float delta = currentWeight - lastWeight;

    if (abs(delta) > weightThreshold) {
      totalWeight += delta;
      lastWeight = currentWeight;

      String type = (delta > 0) ? "Added" : "Removed";
      String log = type + ": " + String(abs(delta),2) +
                   " kg | Total: " + String(totalWeight,2) + " kg";

      Serial.println(log);
      eventQueue.push_back(log);

      lcd.setCursor(0,0);
      lcd.print("Meat Change");
      lcd.setCursor(0,1);
      lcd.print(type.substring(0,3));
      lcd.print(":");
      lcd.print(abs(delta),2);
      lcd.print("kg ");
    }
  }
}
