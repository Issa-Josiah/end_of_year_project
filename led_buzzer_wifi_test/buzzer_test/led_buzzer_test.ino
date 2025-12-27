/* test of the LED 
      connect 
      green led pin to P2
      red led pin to P15
      blue led pin to P16
      buzzer pin to P17
      all negative terminals to ground
*/


#define GREEN_LED 2
#define RED_LED   15
#define BLUE_LED  16
#define BUZZER_PIN 17

void setup() {
  Serial.begin(115200);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.println("LED & Buzzer Test");
}

void loop() {
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BLUE_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  delay(2000);


  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);
  digitalWrite(BLUE_LED, LOW);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(2000);


  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BLUE_LED, HIGH);
  digitalWrite(BUZZER_PIN, LOW);
  delay(2000);

}
