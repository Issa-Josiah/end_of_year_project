#include "HX711.h"

#define DOUT 32
#define CLK  33

HX711 scale;

void setup() {
  Serial.begin(115200);
  scale.begin(DOUT, CLK);

  Serial.println("Remove all weight from load cell");
  delay(3000);

  scale.tare();  // Reset the scale to 0
  Serial.println("Tare done");

  Serial.println("Place a known weight on the load cell");
}

void loop() {
  if (scale.is_ready()) {
    long reading = scale.get_units(10);
    Serial.print("Raw reading: ");
    Serial.println(reading);
  }
  delay(500);
}
