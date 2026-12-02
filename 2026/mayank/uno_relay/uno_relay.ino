// board: Arduino Uno
// 5V 1-channel relay module -> send 'a' in Serial Monitor (9600 baud) to toggle it
//
// Wiring (control side):
//   Relay VCC (+) -> 5V
//   Relay GND (-) -> GND
//   Relay IN  (S) -> A3 (used as a digital output)
//
// Load side (screw terminals): COM + NO = load is ON when the relay is ON.
//                              COM + NC = load is ON when the relay is OFF.
//
// This module is listed as high-level trigger (IN HIGH = relay ON).
// If yours works backwards (clicks ON at start, OFF when the sketch says ON),
// set RELAY_ACTIVE_HIGH to false.

// -------- PIN DEFINITIONS --------
const byte RELAY_PIN = A3;
const byte LED_PIN = LED_BUILTIN;   // D13

// -------- SETTINGS --------
const bool RELAY_ACTIVE_HIGH = true;
const char TOGGLE_CHAR = 'a';

bool relayOn = false;

// -------- RELAY CONTROL --------
void setRelay(bool on)
{
  relayOn = on;
  digitalWrite(RELAY_PIN, (on == RELAY_ACTIVE_HIGH) ? HIGH : LOW);
  digitalWrite(LED_PIN, on);

  Serial.print(millis() / 1000);
  Serial.print(" s: Relay ");
  Serial.println(on ? "ON" : "OFF");
}

// -------- SETUP --------
void setup()
{
  // Set the OFF level before enabling the output so the relay doesn't click at boot
  digitalWrite(RELAY_PIN, RELAY_ACTIVE_HIGH ? LOW : HIGH);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  Serial.begin(9600);
  Serial.println("Relay ready - send 'a' to toggle");
  setRelay(false);
}

// -------- LOOP --------
void loop()
{
  if (Serial.available() == 0) return;

  char c = Serial.read();

  // 'a' or 'A' toggles; newline/carriage return from Serial Monitor are ignored
  if (c == TOGGLE_CHAR || c == toupper(TOGGLE_CHAR))
  {
    setRelay(!relayOn);
  }
}
