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
// Night light with motion: the relay (lamp) turns on only when it is dark enough
// AND the PIR sees motion, and stays on for LAMP_ON_TIME after the last motion.
// The trimpot sets how dark "evening" is. Logic follows the night-sensor
// pcb-230v-attiny85 firmware, adapted to this breadboard's pins.
//
// Differences from the pcb-230v-attiny85 firmware (do not copy pins across blindly):
//   - LED and relay are swapped: here LED = pin 5 (PB0), relay = pin 6 (PB1);
//     on the PCB relay = pin 5 (PB0), LED = pin 6 (PB1).
//   - LDR divider is the other way round: here the LDR is on the GND side
//     (darker = HIGHER reading); on the PCB it is on the 5V side (darker = LOWER).
//   - Same on both: LDR pin 2, trimpot pin 3, PIR pin 7.
//
// Wiring (ATtiny85 physical pins), see attiny85_ldr_trimpot_pir_relay_parts.png
// (18 x 24 perfboard build with HLK-PM01 and 230V terminals: attiny85_ldr_trimpot_pir_relay_perfboard.png):
//   LDR divider:  5V -> 10k resistor -> pin 2 (PB3 / A3) -> LDR -> GND
//                 (LDR on the GND side: darker = higher reading)
//   Trimpot:      leg nearest the screw -> GND, other outer leg -> 5V,
//                 middle leg (wiper) -> pin 3 (PB4 / A2)
//                 clockwise = must get darker before the lamp is allowed on
//   PIR:          VCC -> 5V, GND -> GND, OUT -> 1k resistor -> pin 7 (PB2 / A1)
//   LED:          pin 5 (PB0) -> 220 ohm resistor -> LED (+) ; LED (-) -> GND
//                 on = dark enough, blinks while motion is seen (handy when setting the trimpot)
//                 when day/night changes: 2 blinks = just went dark, 1 blink = just went bright
//                 (see attiny85_ldr_trimpot_pir_relay_led_states.png)
//   Relay driver: pin 6 (PB1) -> 1k resistor -> BC337 base
//                 BC337 base -> 10k resistor -> GND
//                 BC337 emitter -> GND, collector -> relay coil -> 5V
//                 1N4148 across the relay coil, band (cathode) on the 5V side
//   Power:        pin 8 -> 5V, pin 4 -> GND
//   Capacitors:   100nF ceramic ("104") across pin 8 and pin 4, as close to the chip as possible
//                 220uF electrolytic across 5V and GND near the relay, long leg (+) to 5V
//
// Setting the evening level: at the light level where the lamp should start working,
// turn the trimpot until the LED just comes on.
// Keep the relay's COM / NO / NC disconnected from 230V while testing and programming.

#include <avr/wdt.h>

// -------- PIN DEFINITIONS --------
const byte LDR_PIN = A3;       // PB3 = physical pin 2
const byte TRIMPOT_PIN = A2;   // PB4 = physical pin 3
const byte PIR_PIN = A1;       // PB2 = physical pin 7
const byte LED_PIN = 0;        // PB0 = physical pin 5
const byte RELAY_PIN = 1;      // PB1 = physical pin 6, HIGH = relay on

// -------- SETTINGS --------
// Uncomment for short timings while testing on the breadboard:
// #define TEST_TIMINGS

#ifdef TEST_TIMINGS
const unsigned long LAMP_ON_TIME = 10UL * 1000;        // lamp stays on this long after the last motion
const unsigned long WARMUP_TIME = 5UL * 1000;          // PIR settle time after power-up; relay stays off
const unsigned long DAY_NIGHT_CONFIRM_TIME = 1000;     // light level must hold this long before day/night flips
const unsigned long LAMP_SETTLE_TIME = 1000;           // ignore the LDR this long after the lamp switches off
#else
const unsigned long LAMP_ON_TIME = 60UL * 1000;        // lamp stays on this long after the last motion
const unsigned long WARMUP_TIME = 30UL * 1000;         // PIR settle time after power-up; relay stays off
const unsigned long DAY_NIGHT_CONFIRM_TIME = 5000;     // light level must hold this long before day/night flips
const unsigned long LAMP_SETTLE_TIME = 3000;           // ignore the LDR this long after the lamp switches off
#endif
const int HYSTERESIS = 20;                             // readings (0-1023) either side of the trimpot level
const int PIR_THRESHOLD = 400;                         // ~2 V; PIR HIGH (3.3 V) reads ~675, LOW reads ~0
const unsigned long STATE_BLINK_TIME = 250;            // length of each on/off step of the state-change blink

// -------- STATE --------
bool isDark = false;
bool lampOn = false;
bool dayNightPending = false;
unsigned long pendingSince = 0;
unsigned long lastMotionTime = 0;
unsigned long lampOffTime = 0;
byte stateBlinkSteps = 0;      // remaining on/off steps of the state-change blink (0 = none)
unsigned long stateBlinkStepStart = 0;

// -------- HELPERS --------
int readAverage(byte pin)
{
  long sum = 0;
  for (byte i = 0; i < 8; i++)
  {
    sum += analogRead(pin);
  }
  return sum / 8;
}

void setLamp(bool on, unsigned long now)
{
  lampOn = on;
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  if (!on)
  {
    lampOffTime = now;
  }
}

// Blink the LED `count` times (starting with a short off gap) without blocking the loop.
void startStateBlink(byte count, unsigned long now)
{
  stateBlinkSteps = count * 2 + 1;   // odd steps = off, even steps = on
  stateBlinkStepStart = now;
}

// The lamp lights up the LDR, so day/night is only checked while the lamp is off and
// has been off long enough for the room to settle. Otherwise the lamp would switch itself off.
void updateDayNight(unsigned long now)
{
  if (lampOn || now - lampOffTime < LAMP_SETTLE_TIME)
  {
    dayNightPending = false;
    return;
  }

  int ldrLevel = readAverage(LDR_PIN);           // higher = darker
  int thresholdLevel = readAverage(TRIMPOT_PIN); // set with the trimpot
  bool darkNow = isDark ? (ldrLevel > thresholdLevel - HYSTERESIS)
                        : (ldrLevel > thresholdLevel + HYSTERESIS);

  if (darkNow == isDark)
  {
    dayNightPending = false;
  }
  else if (!dayNightPending)
  {
    dayNightPending = true;
    pendingSince = now;
  }
  else if (now - pendingSince >= DAY_NIGHT_CONFIRM_TIME)
  {
    isDark = darkNow;
    dayNightPending = false;
    startStateBlink(isDark ? 2 : 1, now);   // 2 blinks = dark, 1 blink = bright
  }
}

// -------- SETUP --------
void setup()
{
  MCUSR = 0;                     // clear the reset flags so the watchdog can't loop after a reset
  wdt_disable();
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(LED_PIN, OUTPUT);
  wdt_enable(WDTO_2S);           // reset the chip if the loop ever hangs
}

// -------- LOOP --------
void loop()
{
  wdt_reset();
  unsigned long now = millis();

  updateDayNight(now);

  bool motion = analogRead(PIR_PIN) > PIR_THRESHOLD && now >= WARMUP_TIME;
  if (motion)
  {
    lastMotionTime = now;
  }

  if (motion && isDark && !lampOn)
  {
    setLamp(true, now);
  }
  if (lampOn && now - lastMotionTime >= LAMP_ON_TIME)
  {
    setLamp(false, now);
  }

  // LED: state-change blink first; otherwise solid when dark enough, blinking while motion is seen
  if (stateBlinkSteps > 0)
  {
    if (now - stateBlinkStepStart >= STATE_BLINK_TIME)
    {
      stateBlinkSteps--;
      stateBlinkStepStart = now;
    }
    bool stepOn = stateBlinkSteps > 0 && stateBlinkSteps % 2 == 0;
    digitalWrite(LED_PIN, stepOn ? HIGH : LOW);
  }
  else
  {
    bool blink = motion && (now / 150) % 2;
    digitalWrite(LED_PIN, (isDark != blink) ? HIGH : LOW);
  }

  delay(20);
}
