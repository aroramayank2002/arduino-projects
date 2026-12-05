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
// Trimpot test: turning the trimpot fades the LED from off to full brightness.
// Uses the same circuit as attiny85_ldr_trimpot_led (the LDR is not used here).
//
// Trimpot: 10k multiturn (marked "103", ~25 turns end to end),
//          see attiny85_trimpot_led_dimmer_trimpot.png
//   Turn the screw clockwise     -> LED gets brighter
//   Turn the screw anticlockwise -> LED gets dimmer
//   At either end the screw keeps turning (it slips) - that is normal.
//
// Wiring (ATtiny85 physical pins):
//   Trimpot:  outer leg nearest the screw -> GND, other outer leg -> 5V,
//             middle leg (wiper) -> pin 3 (PB4 / A2)
//   LED:      pin 5 (PB0, PWM) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   Power:    pin 8 -> 5V, pin 4 -> GND

// -------- PIN DEFINITIONS --------
const byte TRIMPOT_PIN = A2;   // PB4 = physical pin 3
const byte LED_PIN = 0;        // PB0 = physical pin 5 (supports PWM)

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
}

// -------- LOOP --------
void loop()
{
  int trimpotLevel = analogRead(TRIMPOT_PIN);          // 0 (GND end) .. 1023 (5V end)
  int ledBrightness = map(trimpotLevel, 0, 1023, 0, 255);

  analogWrite(LED_PIN, ledBrightness);                 // turn trimpot -> LED fades
  delay(20);
}
