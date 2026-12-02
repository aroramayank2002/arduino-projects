// board: Arduino Uno
// PIR motion sensor (HC-SR501) -> built-in LED + Serial Monitor (9600 baud)
//
// Wiring:
//   PIR VCC -> 5V
//   PIR GND -> GND
//   PIR OUT -> A0 (used as a digital input)
//
// HC-SR501 may give false triggers for ~30-60 s after power-up while it settles.

// -------- PIN DEFINITIONS --------
const byte PIR_PIN = A0;
const byte LED_PIN = LED_BUILTIN;   // D13

// -------- TIMING --------
const unsigned long CHECK_INTERVAL = 1000;   // check once per second

unsigned long lastCheckTime = 0;

// -------- SETUP --------
void setup()
{
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(9600);
  Serial.println("PIR ready");
}

// -------- LOOP --------
void loop()
{
  unsigned long now = millis();
  if (now - lastCheckTime < CHECK_INTERVAL) return;
  lastCheckTime = now;

  bool motion = digitalRead(PIR_PIN) == HIGH;
  digitalWrite(LED_PIN, motion);

  Serial.print(now / 1000);
  Serial.print(" s: ");
  Serial.println(motion ? "Motion detected" : "No motion");
}
