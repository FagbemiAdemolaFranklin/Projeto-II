#define LIMIT_SWITCH_PIN 32  // Same pin as the top limit switch on the blind controller

void setup() {
  pinMode(LIMIT_SWITCH_PIN, INPUT_PULLUP); // Internal pull-up enabled
  Serial.begin(115200);
}

void loop() {
  if (digitalRead(LIMIT_SWITCH_PIN) == LOW) {
    Serial.println("Limit switch pressed!");
  } else {
    Serial.println("Limit switch not pressed.");
  }
  delay(300);
}
