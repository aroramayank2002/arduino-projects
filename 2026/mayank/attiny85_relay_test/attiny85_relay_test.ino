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
// Relay test: switches a bare 5V relay ON for 2 s, OFF for 2 s, forever.
// The LED shows the same state, so you can see what the relay should be doing.
//
// Wiring (ATtiny85 physical pins), see attiny85_relay_test_parts.png:
//   Relay driver: pin 6 (PB1) -> 1k resistor -> BC337 base
//                 BC337 base -> 10k resistor -> GND (keeps the relay off during reset/upload)
//                 BC337 emitter -> GND
//                 BC337 collector -> relay coil -> 5V
//                 1N4148 across the relay coil, band (cathode) on the 5V side
//                 (BC337 legs, flat side facing you: C B E)
//   Relay:        Songle SRD-05VDC-SL-C, coil = the two pins either side of COM (~70 ohm)
//   LED:          pin 5 (PB0) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   Power:        pin 8 -> 5V, pin 4 -> GND
//   Capacitors:   100nF ceramic ("104") across pin 8 and pin 4, as close to the chip as possible
//                 (decoupling: keeps the ATtiny's supply steady when the relay switches)
//                 220uF electrolytic across 5V and GND near the relay, long leg (+) to 5V
//
// Pin 6 is also an ISP line (MISO), so the relay may click while uploading.
// Keep COM / NO / NC disconnected from 230V while testing.

// -------- PIN DEFINITIONS --------
const byte RELAY_PIN = 1;   // PB1 = physical pin 6, HIGH = relay on
const byte LED_PIN = 0;     // PB0 = physical pin 5

// -------- TIMING --------
const unsigned long SWITCH_TIME = 2000;   // ms in each state

// -------- SETUP --------
void setup()
{
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
}

// -------- LOOP --------
void loop()
{
  digitalWrite(RELAY_PIN, HIGH);   // relay ON (click)
  digitalWrite(LED_PIN, HIGH);
  delay(SWITCH_TIME);

  digitalWrite(RELAY_PIN, LOW);    // relay OFF (click)
  digitalWrite(LED_PIN, LOW);
  delay(SWITCH_TIME);
}
