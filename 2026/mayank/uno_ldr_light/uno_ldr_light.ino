// board: Arduino Uno
// LDR (light sensor) -> built-in LED + Serial Monitor (9600 baud)
//
// Wiring (voltage divider):
//   5V -> LDR -> A1 -> 10k resistor -> GND
//
// More light = lower LDR resistance = higher reading (0-1023).
// Uses A1 so it can share the breadboard with the PIR sketch on A0.

// -------- PIN DEFINITIONS --------
const byte LDR_PIN = A1;
const byte LED_PIN = LED_BUILTIN;   // D13

// -------- SETTINGS --------
const int DARK_THRESHOLD = 300;              // below this = dark; tune for your room
const unsigned long CHECK_INTERVAL = 1000;   // check once per second

unsigned long lastCheckTime = 0;

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(9600);
  Serial.println("LDR ready");
}

// -------- LOOP --------
void loop()
{
  unsigned long now = millis();
  if (now - lastCheckTime < CHECK_INTERVAL) return;
  lastCheckTime = now;

  int light = analogRead(LDR_PIN);           // 0 (dark) .. 1023 (bright)
  int percent = map(light, 0, 1023, 0, 100);
  bool dark = light < DARK_THRESHOLD;

  digitalWrite(LED_PIN, dark);               // LED on when it's dark

  Serial.print(now / 1000);
  Serial.print(" s: light = ");
  Serial.print(light);
  Serial.print(" (");
  Serial.print(percent);
  Serial.print("%) ");
  Serial.println(dark ? "Dark" : "Bright");
}
