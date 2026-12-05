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
// LDR test: the LED dims as the light gets brighter and glows brighter in the dark.
// Auto-ranging: it remembers the brightest and darkest readings seen since power-up and
// spreads the LED's full brightness over that range. So in normal room light the LED starts
// near off, and covering the LDR with your hand takes it to full brightness.
// Tip: after power-up, cover the LDR once and uncover it, so it learns both ends.
// Smoothing: the reading follows the light over about half a second, so the LED fades
// steadily and does not pulse if some of its own light reaches the LDR.
// Uses the same circuit as attiny85_ldr_trimpot_led (the trimpot is not used here).
//
// Wiring (ATtiny85 physical pins):
//   LDR divider:  5V -> 10k resistor -> pin 2 (PB3 / A3) -> LDR -> GND
//                 (LDR on the GND side: brighter light = lower resistance = lower reading)
//   LED:          pin 5 (PB0, PWM) -> LED (+) ; LED (-) -> 220 ohm..1k resistor -> GND
//                 (the resistor can be on either side of the LED)
//   Power:        pin 8 -> 5V, pin 4 -> GND

// -------- PIN DEFINITIONS --------
const byte LDR_PIN = A3;   // PB3 = physical pin 2
const byte LED_PIN = 0;    // PB0 = physical pin 5 (supports PWM)

// -------- SETTINGS --------
const int MIN_SPAN = 40;   // smallest reading range to spread over (stops flicker from tiny changes)
const byte SMOOTHING = 4; // reading moves 1/2^SMOOTHING of the way each 20 ms (4 -> ~0.5 s to settle)

// -------- STATE --------
int brightestLevel = 1023; // lowest reading seen (most light)
int darkestLevel = 0;      // highest reading seen (least light)
long smoothedLevel = 0;    // smoothed reading, scaled up by 2^SMOOTHING for precision

// -------- HELPERS --------
int readLdr()
{
  long sum = 0;
  for (byte i = 0; i < 8; i++)
  {
    sum += analogRead(LDR_PIN);
  }
  return sum / 8;                                  // 0 (bright) .. 1023 (dark)
}

// -------- SETUP --------
void setup()
{
  pinMode(LED_PIN, OUTPUT);
  int level = readLdr();
  smoothedLevel = (long)level << SMOOTHING;
  brightestLevel = level;                          // start with the room light as "bright"
  darkestLevel = level + MIN_SPAN;
}

// -------- LOOP --------
void loop()
{
  // smooth the reading: move a fraction of the way toward the new value each time
  smoothedLevel += readLdr() - (smoothedLevel >> SMOOTHING);
  int ldrLevel = smoothedLevel >> SMOOTHING;

  // learn the range
  if (ldrLevel < brightestLevel) brightestLevel = ldrLevel;
  if (ldrLevel > darkestLevel) darkestLevel = ldrLevel;
  if (darkestLevel - brightestLevel < MIN_SPAN) darkestLevel = brightestLevel + MIN_SPAN;

  // 0 = as bright as seen so far, 255 = as dark as seen so far
  long position = map(ldrLevel, brightestLevel, darkestLevel, 0, 255);
  position = constrain(position, 0, 255);

  // brightness curve: eyes notice small changes at low brightness much more than at high
  int ledBrightness = (position * position) / 255;

  analogWrite(LED_PIN, ledBrightness);             // darker -> brighter LED
  delay(20);
}
