#include "HX711.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define DOUT 32
#define CLK  33
#define CALIBRATION_FACTOR 42300

HX711 scale;
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  lcd.begin(16, 2);
  lcd.backlight();

  scale.begin(DOUT, CLK);
  scale.set_scale(CALIBRATION_FACTOR);
  scale.tare();

  lcd.print("LoadCell Ready");
  Serial.println("LoadCell ready, place weight...");
}

void loop() {
  if (scale.is_ready()) {
    float weight = scale.get_units(10);
    Serial.print("Weight: ");
    Serial.print(weight, 2);
    Serial.println(" kg");

    lcd.setCursor(0,1);
    lcd.print("Weight: ");
    lcd.print(weight, 2);
    lcd.print("kg");
  } else {
    Serial.println("Scale not ready");
  }
  delay(500);
}
