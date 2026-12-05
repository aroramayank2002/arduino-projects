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
// Turns the LED on when the LDR's resistance is higher than the trimpot setting
// (i.e. when it gets darker than the level set with the trimpot).
//
// Wiring (ATtiny85 physical pins):
//   LDR divider:  5V -> 10k resistor -> pin 2 (PB3 / A3) -> LDR -> GND
//                 (LDR on the GND side, so more resistance = more voltage)
//   Trimpot:      outer legs to 5V and GND, middle (wiper) -> pin 3 (PB4 / A2)
//   LED:          pin 5 (PB0) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   Power:        pin 8 -> 5V, pin 4 -> GND
//
// Pins 2 and 3 are not used for programming, so the ISP wires can stay connected.

// -------- PIN DEFINITIONS --------
const byte LDR_PIN = A3;       // PB3 = physical pin 2
const byte TRIMPOT_PIN = A2;   // PB4 = physical pin 3
const byte LED_PIN = 0;        // PB0 = physical pin 5

// -------- SETTINGS --------
const int HYSTERESIS = 10;     // stops the LED flickering when the two readings are close

bool ledOn = false;

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
}

// -------- LOOP --------
void loop()
{
  int ldrLevel = analogRead(LDR_PIN);           // 0..1023, higher = LDR resistance higher (darker)
  int thresholdLevel = analogRead(TRIMPOT_PIN); // 0..1023, set with the trimpot

  if (!ledOn && ldrLevel > thresholdLevel + HYSTERESIS)
  {
    ledOn = true;
  }
  else if (ledOn && ldrLevel < thresholdLevel - HYSTERESIS)
  {
    ledOn = false;
  }

  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  delay(50);
}
