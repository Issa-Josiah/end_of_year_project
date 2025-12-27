#include <WiFi.h>
#include <LiquidCrystal_I2C.h>

// Wi-Fi credentials
const char* ssid = "Issa";
const char* password = "Password1";

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  lcd.begin(16, 2);
  lcd.backlight();
  lcd.print("WiFi Test");

  Serial.println("Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected to Wi-Fi!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    lcd.clear();
    lcd.print("WiFi Connected");
    lcd.setCursor(0,1);
    lcd.print(WiFi.localIP());
  } else {
    Serial.println("\nFailed to connect");
    lcd.clear();
    lcd.print("WiFi Failed");
  }
}

void loop() {
  // nothing here
}
