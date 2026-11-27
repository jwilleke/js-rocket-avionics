// buzzer-check -- drive the PS1240 the way the CARRIER wires it, so a Mac
// microphone can judge it (tools: buzzer-check/listen.sh).
//
// The carrier puts the buzzer between D0 and D2, driven in opposite phase
// (hardware/PS1240-buzzer/PS1240-buzzer.md, #25). bringup-cam drives D0 against
// ground, which on the carrier leaves D2 floating: no current, no sound.
//
// Two phases, each 3 beeps of 150 ms at 4 kHz (the part's sweet spot):
//   A  D0 and D2 in antiphase   <- the carrier's real drive; must be loud
//   B  D0 only                  <- bringup-cam's drive; expected quiet/silent
// Serial prints "MARK A START"/"MARK A END" etc. with millis(), which the
// listener uses to window the recording. The sequence repeats every 12 s.
//
// D2 is GPIO3, an ESP32-S3 strapping pin: it is not touched until after boot.
// NOT FLIGHT FIRMWARE.

#include <Arduino.h>
#include "driver/ledc.h"

static const int PIN_D0 = 1;   // GPIO1
static const int PIN_D2 = 3;   // GPIO3
static const uint32_t FREQ = 4000;

static void tone_setup(int ch, int pin, bool invert) {
  ledc_channel_config_t c = {};
  c.gpio_num = pin;
  c.speed_mode = LEDC_LOW_SPEED_MODE;
  c.channel = (ledc_channel_t)ch;
  c.timer_sel = LEDC_TIMER_0;
  c.duty = 0;
  c.hpoint = 0;
  c.flags.output_invert = invert ? 1 : 0;
  ledc_channel_config(&c);
}

static void duty(int ch, uint32_t d) {
  ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)ch, d);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)ch);
}

static void beeps(const char *name, bool both) {
  Serial.printf("MARK %s START %lu\n", name, millis());
  for (int i = 0; i < 3; i++) {
    duty(0, 512);
    if (both) duty(1, 512);
    delay(150);
    duty(0, 0);
    duty(1, 0);
    delay(150);
  }
  Serial.printf("MARK %s END %lu\n", name, millis());
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  ledc_timer_config_t t = {};
  t.speed_mode = LEDC_LOW_SPEED_MODE;
  t.duty_resolution = LEDC_TIMER_10_BIT;
  t.timer_num = LEDC_TIMER_0;
  t.freq_hz = FREQ;
  t.clk_cfg = LEDC_AUTO_CLK;
  ledc_timer_config(&t);
  tone_setup(0, PIN_D0, false);
  tone_setup(1, PIN_D2, true);     // inverted = opposite phase
  Serial.println("buzzer-check ready");
}

void loop() {
  delay(2000);
  beeps("A", true);
  delay(2000);
  beeps("B", false);
  delay(4000);
}
