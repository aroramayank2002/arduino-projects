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
// Turns the LED and the relay on when the LDR's resistance is higher than the
// trimpot setting (i.e. when it gets darker than the level set with the trimpot).
// Same as attiny85_ldr_trimpot_led, plus a 5V relay on a free pin.
//
// Wiring (ATtiny85 physical pins), see attiny85_ldr_trimpot_relay_parts.png:
//   LDR divider:  5V -> 10k resistor -> pin 2 (PB3 / A3) -> LDR -> GND
//                 (LDR on the GND side, so more resistance = more voltage)
//   Trimpot:      leg nearest the screw -> GND, other outer leg -> 5V,
//                 middle leg (wiper) -> pin 3 (PB4 / A2)
//                 clockwise = must get darker before the relay switches on
//   LED:          pin 5 (PB0) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   Relay driver (as in night-sensor pcb-230v-attiny85):
//                 pin 6 (PB1) -> 1k resistor -> BC337 base
//                 BC337 base -> 10k resistor -> GND (keeps the relay off during reset/upload)
//                 BC337 emitter -> GND
//                 BC337 collector -> relay coil -> 5V
//                 1N4148 across the relay coil, band (cathode) on the 5V side
//                 (BC337 legs, flat side facing you: C B E)
//   Power:        pin 8 -> 5V, pin 4 -> GND
//   Capacitors:   100nF ceramic ("104") across pin 8 and pin 4, as close to the chip as possible
//                 (decoupling: keeps the ATtiny's supply steady when the relay switches)
//                 220uF electrolytic across 5V and GND near the relay, long leg (+) to 5V
//
// Pin 6 is also an ISP line (MISO), so the relay may click while uploading.
// Keep any mains load disconnected while programming.

// -------- PIN DEFINITIONS --------
const byte LDR_PIN = A3;       // PB3 = physical pin 2
const byte TRIMPOT_PIN = A2;   // PB4 = physical pin 3
const byte LED_PIN = 0;        // PB0 = physical pin 5
const byte RELAY_PIN = 1;      // PB1 = physical pin 6, HIGH = relay on

// -------- SETTINGS --------
const int HYSTERESIS = 10;                     // stops flickering when the two readings are close
const unsigned long MIN_SWITCH_TIME = 2000;    // relay stays in a state at least this long (ms)

bool isDark = false;
unsigned long lastSwitchTime = 0;

// -------- OUTPUT CONTROL --------
void setOutputs(bool on)
{
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);
}

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  setOutputs(false);
}

// -------- LOOP --------
void loop()
{
  int ldrLevel = analogRead(LDR_PIN);           // 0..1023, higher = LDR resistance higher (darker)
  int thresholdLevel = analogRead(TRIMPOT_PIN); // 0..1023, set with the trimpot

  unsigned long now = millis();
  bool canSwitch = (now - lastSwitchTime >= MIN_SWITCH_TIME);

  if (canSwitch && !isDark && ldrLevel > thresholdLevel + HYSTERESIS)
  {
    isDark = true;
    lastSwitchTime = now;
    setOutputs(true);
  }
  else if (canSwitch && isDark && ldrLevel < thresholdLevel - HYSTERESIS)
  {
    isDark = false;
    lastSwitchTime = now;
    setOutputs(false);
  }

  delay(50);
}
