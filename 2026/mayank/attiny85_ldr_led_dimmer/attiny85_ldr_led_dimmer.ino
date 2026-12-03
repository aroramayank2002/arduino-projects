// board: ATtiny25/45/85 (attiny by David A. Mellis)
// Tools: Processor ATtiny85, Clock Internal 8 MHz, Programmer "Arduino as ISP"
//
// Programming guide (Arduino Uno as ISP):
//   https://www.instructables.com/How-to-Program-an-Attiny85-From-an-Arduino-Uno/
// Note: burning the bootloader from the Arduino IDE failed ("programmer is not responding"),
// so ArduinoISP, Burn Bootloader and the uploads were done with Claude Code (arduino-cli):
//   arduino-cli burn-bootloader -b attiny:avr:ATtinyX5:cpu=attiny85,clock=internal8 -P arduinoasisp -p <port>
//
// LDR test: the LED dims as the light gets brighter and glows brighter in the dark.
// Uses the same circuit as attiny85_ldr_trimpot_led (the trimpot is not used here).
//
// Wiring (ATtiny85 physical pins):
//   LDR divider:  5V -> 10k resistor -> pin 2 (PB3 / A3) -> LDR -> GND
//                 (LDR on the GND side: brighter light = lower resistance = lower reading)
//   LED:          pin 5 (PB0, PWM) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//   Power:        pin 8 -> 5V, pin 4 -> GND

// -------- PIN DEFINITIONS --------
const byte LDR_PIN = A3;   // PB3 = physical pin 2
const byte LED_PIN = 0;    // PB0 = physical pin 5 (supports PWM)

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
}

// -------- LOOP --------
void loop()
{
  int ldrLevel = analogRead(LDR_PIN);              // 0 (bright) .. 1023 (dark)
  int ledBrightness = map(ldrLevel, 0, 1023, 0, 255);

  analogWrite(LED_PIN, ledBrightness);             // brighter light -> dimmer LED
  delay(20);
}
