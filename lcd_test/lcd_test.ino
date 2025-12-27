#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Wire.begin(21, 22);
  lcd.begin(16, 2);
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("LCD Test");
  lcd.setCursor(0,1);
  lcd.print("Hello World!");
  Serial.begin(115200);
  Serial.println("LCD should display Hello World!");
}

void loop() {
  // nothing
}
