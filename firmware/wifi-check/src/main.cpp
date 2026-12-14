// wifi-check -- cam board self-test you can read over Wi-Fi, no USB needed.
//
// Starts an open access point `cam-check` (no password). Join it from a laptop
// or phone and open http://192.168.4.1 -- it refreshes every 2 s. Bench only,
// NOT FLIGHT FIRMWARE: the design keeps Wi-Fi off in flight.
//
// Shows: why the chip last reset (BROWNOUT = the supply sagged), boot count,
// uptime, chip temperature, Wi-Fi clients, I2C scan, BMP388 temperature /
// pressure / altitude, LSM6DSO32 accel and gyro, GPS sentence counts and fix
// detail from D1 (the carrier's LINK_GPS, #26) -- no position, microSD, camera
// ID. NOT shown: battery voltage -- BAT+/BAT- have no divider (LiPo-500mAh.md).
//
// http://192.168.4.1/capture returns one JPEG from the camera, 800 x 600, the
// same settings as bringup-cam. The camera is started on the first request,
// not at boot, so the page above works even when the camera does not. Its
// XCLK uses LEDC timer 3 / channel 7, clear of the buzzer's ledcAttach.
//
// Sign of life without Wi-Fi: orange LED (GPIO21) double-blinks every 2 s, and
// the buzzer chirps 1 at boot, 2 when the AP is up, 3 every 5 s. GPIO21 is also
// the SD card's chip select on the Sense board; the LED is blinked only while
// the SD is idle, and the SD is read once at boot.

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <SD.h>
#include "esp_system.h"
#include "soc/gpio_struct.h"
#include "esp_camera.h"

static const int PIN_SDA = 5;      // D4
static const int PIN_SCL = 6;      // D5
static const int GPS_RX  = 2;      // D1, GPIO2
static const uint8_t BMP_ADDR = 0x77, LSM_ADDR = 0x6A;

WebServer server(80);
Preferences prefs;
static uint32_t bootCount = 0;
static String sdInfo = "not checked", camInfo = "not checked";

// ---- buzzer: D0 (GPIO1) vs D2 (GPIO3), opposite phase (PS1240-buzzer.md) ----
static void chirp(int n, int ms = 150) {
  for (int i = 0; i < n; i++) {
    ledcAttach(1, 4000, 10); ledcAttach(3, 4000, 10);
    GPIO.func_out_sel_cfg[3].inv_sel = 1;
    ledcWrite(1, 512); ledcWrite(3, 512);
    delay(ms);
    ledcWrite(1, 0); ledcWrite(3, 0);
    ledcDetach(1); ledcDetach(3);
    delay(ms);
  }
}

// ---- I2C helpers ----
static int rd8(uint8_t a, uint8_t r) {
  Wire.beginTransmission(a); Wire.write(r);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(a, (uint8_t)1) != 1) return -1;
  return Wire.read();
}
static bool rdn(uint8_t a, uint8_t r, uint8_t *b, int n) {
  Wire.beginTransmission(a); Wire.write(r);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(a, (uint8_t)n) != n) return false;
  for (int i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}
static void wr8(uint8_t a, uint8_t r, uint8_t v) {
  Wire.beginTransmission(a); Wire.write(r); Wire.write(v); Wire.endTransmission();
}

// ---- BMP388: Bosch float compensation (BMP388 datasheet 9.x) ----
static double t1, t2, t3, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11;
static bool bmpCal = false;
static bool bmpLoadCal() {
  uint8_t c[21];
  if (!rdn(BMP_ADDR, 0x31, c, 21)) return false;
  auto u16 = [&](int i) { return (uint16_t)(c[i] | c[i + 1] << 8); };
  auto s16 = [&](int i) { return (int16_t)(c[i] | c[i + 1] << 8); };
  t1 = u16(0) * 256.0;                    t2 = u16(2) / 1073741824.0;
  t3 = (int8_t)c[4] / 281474976710656.0;
  p1 = (s16(5) - 16384) / 1048576.0;      p2 = (s16(7) - 16384) / 536870912.0;
  p3 = (int8_t)c[9] / 4294967296.0;       p4 = (int8_t)c[10] / 137438953472.0;
  p5 = u16(11) * 8.0;                     p6 = u16(13) / 64.0;
  p7 = (int8_t)c[15] / 256.0;             p8 = (int8_t)c[16] / 32768.0;
  p9 = s16(17) / 281474976710656.0;       p10 = (int8_t)c[19] / 281474976710656.0;
  p11 = (int8_t)c[20] / 36893488147419103232.0;
  return true;
}
static bool bmpRead(double &tc, double &pa) {
  if (!bmpCal) bmpCal = bmpLoadCal();
  if (!bmpCal) return false;
  wr8(BMP_ADDR, 0x1B, 0x33);              // pressure + temperature on, normal mode
  uint8_t d[6];
  if (!rdn(BMP_ADDR, 0x04, d, 6)) return false;
  double up = d[0] | d[1] << 8 | (uint32_t)d[2] << 16;
  double ut = d[3] | d[4] << 8 | (uint32_t)d[5] << 16;
  double a = ut - t1, tl = a * t2 + a * a * t3;
  double o1 = p5 + p6 * tl + p7 * tl * tl + p8 * tl * tl * tl;
  double o2 = up * (p1 + p2 * tl + p3 * tl * tl + p4 * tl * tl * tl);
  double pp = up * up, q = p9 + p10 * tl;
  pa = o1 + o2 + pp * q + pp * up * p11;
  tc = tl;
  return true;
}

// ---- IMU ----
static bool imuRead(float *a, float *g) {
  uint8_t b[12];
  if (!rdn(LSM_ADDR, 0x22, b, 12)) return false;   // gyro XYZ then accel XYZ
  for (int i = 0; i < 3; i++) {
    g[i] = (int16_t)(b[2*i] | b[2*i+1] << 8) * 0.070f;              // 2000 dps: 70 mdps/LSB
    a[i] = (int16_t)(b[6+2*i] | b[7+2*i] << 8) * 0.000976f;         // +/-32 g
  }
  return true;
}

// ---- GPS: counts and fix detail only, never a position ----
static uint32_t gpsBytes = 0, gpsLines = 0, gpsGood = 0, gpsBad = 0;
static int gpsFix = -1, gpsUsed = -1, inView[6] = {0}; static float gpsHdop = -1;
static char talkers[6][3] = {"GP", "GL", "GA", "GB", "BD", "GQ"};
static char line[128]; static int ll = 0;

static void gpsLine() {
  if (!(ll > 6 && line[0] == '$')) return;
  gpsLines++;
  uint8_t cs = 0; int i = 1; while (i < ll && line[i] != '*') cs ^= line[i++];
  if (!(line[i] == '*' && (uint8_t)strtol(line + i + 1, nullptr, 16) == cs)) { gpsBad++; return; }
  gpsGood++;
  char *f[20]; int n = 0; char *p = line;
  for (; n < 20; n++) { f[n] = p; char *c = strchr(p, ','); if (!c) break; *c = 0; p = c + 1; }
  if (!strcmp(f[0] + 3, "GGA") && n > 8) { gpsFix = atoi(f[6]); gpsUsed = atoi(f[7]); gpsHdop = atof(f[8]); }
  if (!strcmp(f[0] + 3, "GSV") && n > 3)
    for (int t = 0; t < 6; t++) if (!strncmp(f[0] + 1, talkers[t], 2)) inView[t] = atoi(f[3]);
}
static void gpsPoll() {
  while (Serial1.available()) {
    char c = Serial1.read(); gpsBytes++;
    if (c == '\n') { line[ll] = 0; gpsLine(); ll = 0; }
    else if (c != '\r' && ll < (int)sizeof(line) - 1) line[ll++] = c;
  }
}

// ---- boot-time checks: microSD and camera ID ----
static void checkSd() {
  SPI.begin(7, 8, 9, 21);
  if (!SD.begin(21, SPI)) { sdInfo = "NO CARD (or not the Sense board)"; return; }
  sdInfo = "card " + String((unsigned long)(SD.cardSize() / 1048576)) + " MB, used " + String((unsigned long)(SD.usedBytes() / 1048576)) + " MB";
  SD.end();
}
static void checkCamera() {
  ledcAttach(10, 20000000, 1); ledcWrite(10, 1);          // XCLK 20 MHz on GPIO10
  delay(20);
  Wire1.begin(40, 39, 100000);                            // SCCB: SIOD 40, SIOC 39
  for (uint8_t addr : {(uint8_t)0x3C}) {
    Wire1.beginTransmission(addr); Wire1.write(0x30); Wire1.write(0x0A);
    if (Wire1.endTransmission(false) == 0 && Wire1.requestFrom(addr, (uint8_t)2) == 2) {
      int h = Wire1.read(), l = Wire1.read();
      camInfo = "PID 0x" + String(h << 8 | l, HEX) + ((h << 8 | l) == 0x3660 ? "  PASS (OV3660)" : "  unexpected");
      return;
    }
  }
  camInfo = "NO ANSWER (ribbon, or not the Sense board)";
}

// ---- /capture: one JPEG, camera started on first use ----
static bool camStarted = false;
static String camErr;
static bool startCamera() {
  if (camStarted) return true;
  ledcDetach(10);                 // release the ID check's XCLK
  Wire1.end();                    // and its SCCB pins; the camera driver takes both
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_7;
  c.ledc_timer   = LEDC_TIMER_3;
  c.pin_d0 = 15; c.pin_d1 = 17; c.pin_d2 = 18; c.pin_d3 = 16;
  c.pin_d4 = 14; c.pin_d5 = 12; c.pin_d6 = 11; c.pin_d7 = 48;
  c.pin_xclk = 10; c.pin_pclk = 13; c.pin_vsync = 38; c.pin_href = 47;
  c.pin_sccb_sda = 40; c.pin_sccb_scl = 39;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.frame_size   = FRAMESIZE_SVGA;
  c.pixel_format = PIXFORMAT_JPEG;
  c.grab_mode    = CAMERA_GRAB_LATEST;
  c.fb_location  = CAMERA_FB_IN_PSRAM;
  c.jpeg_quality = 12;
  c.fb_count     = 2;
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) { camErr = "esp_camera_init failed: 0x" + String(err, HEX) + (psramFound() ? "" : " (no PSRAM)"); return false; }
  camStarted = true;
  return true;
}
static void capture() {
  if (!startCamera()) { server.send(500, "text/plain", camErr); return; }
  camera_fb_t *fb = esp_camera_fb_get();          // first frame after start can be stale
  if (fb) esp_camera_fb_return(fb);
  fb = esp_camera_fb_get();
  if (!fb) { server.send(500, "text/plain", "no frame from the camera"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "image/jpeg", (const char *)fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

static const char *resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "POWER-ON (clean start)";
    case ESP_RST_SW: return "software reset";
    case ESP_RST_PANIC: return "PANIC (crash)";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "BROWNOUT  <-- supply sagged";
    case ESP_RST_DEEPSLEEP: return "deep sleep wake";
    case ESP_RST_USB: return "USB reset";
    default: return "other";
  }
}

static void page() {
  String s = "<meta http-equiv=refresh content=2><pre style='font:16px monospace'>";

  s += "== ESP32-S3 (XIAO cam board) ==\n";
  s += "uptime       " + String(millis() / 1000) + " s     boots " + String(bootCount) + "     free heap " + String(ESP.getFreeHeap()) + "\n";
  s += String("last reset   ") + resetName(esp_reset_reason()) + "\n";
  s += "chip temp    " + String(temperatureRead(), 1) + " C\n";
  s += "Wi-Fi        " + String(WiFi.softAPgetStationNum()) + " client(s) on cam-check\n";
  s += "I2C scan    ";
  for (uint8_t a = 1; a < 127; a++) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) s += " 0x" + String(a, HEX); }
  s += "\nbattery      not readable (no divider on the BAT pads)\n";

  int bmp = rd8(BMP_ADDR, 0x00), lsm = rd8(LSM_ADDR, 0x0F);
  s += String("\n== BMP388 pressure/temperature  (I2C 0x77) ==\nchip id      ") + (bmp < 0 ? String("NO ANSWER") : "0x" + String(bmp, HEX)) + (bmp == 0x50 ? "   PASS" : "   FAIL") + "\n";
  double tc, pa;
  if (bmpRead(tc, pa)) s += "temperature  " + String(tc, 1) + " C\npressure     " + String(pa / 100.0, 1) + " hPa\naltitude     " + String(44330.0 * (1 - pow(pa / 101325.0, 0.1903)), 0) + " m  (vs standard sea level, not true height)\n";

  s += String("\n== LSM6DSO32 accel/gyro  (I2C 0x6A) ==\nwho am i     ") + (lsm < 0 ? String("NO ANSWER") : "0x" + String(lsm, HEX)) + (lsm == 0x6C ? "   PASS" : "   FAIL") + "\n";
  float a[3], g[3];
  if (imuRead(a, g)) s += "accel (g)    " + String(a[0], 2) + "  " + String(a[1], 2) + "  " + String(a[2], 2) + "    |a| = " + String(sqrtf(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]), 2) + "  (about 1 at rest)\ngyro (dps)   " + String(g[0], 1) + "  " + String(g[1], 1) + "  " + String(g[2], 1) + "\n";

  s += "\n== L76K GNSS  (UART on D1, from the lora board's L76K) ==\n";
  s += "bytes " + String(gpsBytes) + "   sentences " + String(gpsLines) + "   good " + String(gpsGood) + "   bad " + String(gpsBad);
  s += gpsLines ? (gpsBad == 0 ? "   PASS\n" : "   BAD SENTENCES\n") : "   NO DATA (lora board off, or LINK_GPS jumper open)\n";
  if (gpsFix >= 0) {
    s += "fix          " + String(gpsFix ? "YES" : "none") + "     satellites used " + String(gpsUsed) + "     HDOP " + String(gpsHdop, 1) + "\nin view     ";
    for (int t = 0; t < 6; t++) if (inView[t]) s += String(" ") + talkers[t] + ":" + inView[t];
    s += "\n";
  }

  s += "\n== OV3660 camera  (SCCB 0x3C) ==\n" + camInfo + "\n";
  s += "picture      <a href=/capture>/capture</a>" + String(camStarted ? "  (camera running)" : "") + "\n";
  s += "\n== microSD card ==\n" + sdInfo + "\n";
  s += "</pre>";
  server.send(200, "text/html", s);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT); digitalWrite(LED_BUILTIN, HIGH);   // off (active low)
  chirp(1);                       // alive, before Wi-Fi starts
  prefs.begin("cam", false); bootCount = prefs.getUInt("boots", 0) + 1; prefs.putUInt("boots", bootCount);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  wr8(LSM_ADDR, 0x10, 0x74);      // accel 833 Hz, +/-32 g -- else it reads 0 g after a power cycle
  wr8(LSM_ADDR, 0x11, 0x7C);      // gyro 833 Hz, 2000 dps
  Serial1.begin(9600, SERIAL_8N1, GPS_RX, -1);
  checkSd();
  checkCamera();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("cam-check");            // open, no password: bench only
  server.on("/", page);
  server.on("/capture", capture);
  server.begin();
  chirp(2);                       // access point is up
}

void loop() {
  server.handleClient(); gpsPoll();
  static uint32_t last = 0, lastLed = 0;
  if (millis() - last > 5000) { last = millis(); chirp(3, 70); }
  if (millis() - lastLed > 2000) {
    lastLed = millis();
    for (int i = 0; i < 2; i++) { digitalWrite(LED_BUILTIN, LOW); delay(120); digitalWrite(LED_BUILTIN, HIGH); delay(120); }
  }
}
