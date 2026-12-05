// board: ATtiny25/45/85 (attiny by David A. Mellis)
// Tools: Processor ATtiny85, Clock Internal 8 MHz, Programmer "Arduino as ISP"
//
// Programming guide (Arduino Uno as ISP):
//   https://www.instructables.com/How-to-Program-an-Attiny85-From-an-Arduino-Uno/
// Note: burning the bootloader from the Arduino IDE failed ("programmer is not responding"),
// so ArduinoISP, Burn Bootloader and the uploads were done with Claude Code (arduino-cli):
//   arduino-cli burn-bootloader -b attiny:avr:ATtinyX5:cpu=attiny85,clock=internal8 -P arduinoasisp -p <port>
// Follow-up notes from the perfboard build (open issues, next steps): ../follow-up.txt
//
// PIR test: the LED and the relay turn on while the PIR (HC-SR501) sees motion.
//
// Wiring (ATtiny85 physical pins):
//   PIR:    VCC -> 5V, GND -> GND, OUT -> 1k resistor -> pin 7 (PB2 / A1)
//           (1k protects pin 7, which is also the SCK programming line)
//   LED:    pin 5 (PB0) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   Relay driver (same as attiny85_relay_test, see attiny85_relay_test_parts.png):
//           pin 6 (PB1) -> 1k resistor -> BC337 base
//           BC337 base -> 10k resistor -> GND
//           BC337 emitter -> GND, collector -> relay coil -> 5V
//           1N4148 across the relay coil, band (cathode) on the 5V side
//   Power:  pin 8 -> 5V, pin 4 -> GND
//   Capacitors: 100nF ceramic ("104") across pin 8 and pin 4, as close to the chip as possible
//               (decoupling: keeps the ATtiny's supply steady when the relay switches)
//               220uF electrolytic across 5V and GND near the relay, long leg (+) to 5V
//
// The PIR's OUT is only 3.3 V when HIGH, which is too close to the ATtiny's
// digital HIGH threshold at 5 V (about 3.0 V). So it is read as analog instead:
// above PIR_THRESHOLD = motion.
// How long the relay stays on is set by the PIR's own time knob (minimum ~3 s).
// The HC-SR501 may give false triggers for ~30-60 s after power-up while it settles.
// Keep the relay's COM / NO / NC disconnected from 230V while testing and programming.

// -------- PIN DEFINITIONS --------
const byte PIR_PIN = A1;     // PB2 = physical pin 7
const byte LED_PIN = 0;      // PB0 = physical pin 5
const byte RELAY_PIN = 1;    // PB1 = physical pin 6, HIGH = relay on

// -------- SETTINGS --------
const int PIR_THRESHOLD = 400;   // ~2 V; PIR HIGH (3.3 V) reads ~675, LOW reads ~0

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
}

// -------- LOOP --------
void loop()
{
  bool motion = analogRead(PIR_PIN) > PIR_THRESHOLD;

  digitalWrite(LED_PIN, motion ? HIGH : LOW);
  digitalWrite(RELAY_PIN, motion ? HIGH : LOW);
  delay(50);
}
