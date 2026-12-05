// board: ATtiny25/45/85 (attiny by David A. Mellis)
// Tools: Processor ATtiny85, Clock Internal 8 MHz, Programmer "Arduino as ISP"
//
// Programming guide (Arduino Uno as ISP):
//   https://www.instructables.com/How-to-Program-an-Attiny85-From-an-Arduino-Uno/
// Note: burning the bootloader from the Arduino IDE failed ("programmer is not responding"),
// so ArduinoISP, Burn Bootloader and the uploads were done with Claude Code (arduino-cli):
//   arduino-cli burn-bootloader -b attiny:avr:ATtinyX5:cpu=attiny85,clock=internal8 -P arduinoasisp -p <port>
// Follow-up notes from the perfboard build (open issues, next steps): ../follow-up.txt
// Upload through an Uno running ArduinoISP (10 uF+ capacitor on Uno RESET -> GND).
//
// Wiring:
//   ATtiny pin 5 (PB0) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   ATtiny pin 8 -> 5V, pin 4 -> GND

// -------- PIN DEFINITIONS --------
const byte LED_PIN = 0;   // PB0 = physical pin 5

// -------- TIMING --------
const unsigned long BLINK_TIME = 600;

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
}

// -------- LOOP --------
void loop()
{
  digitalWrite(LED_PIN, HIGH);   // LED ON
  delay(BLINK_TIME);

  digitalWrite(LED_PIN, LOW);    // LED OFF
  delay(BLINK_TIME);
}
