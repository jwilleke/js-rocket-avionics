// wifi-check -- cam board self-test you can read over Wi-Fi, no USB needed.
//
// Starts an access point `cam-check` (password 12345678). Join it from a laptop
// or phone and open http://192.168.4.1 -- it refreshes every 2 s. Bench only,
// NOT FLIGHT FIRMWARE: the design keeps Wi-Fi off in flight.
//
// Reports uptime, the BMP388 and LSM6DSO32 (I2C D4/D5), one IMU reading, and
// GPS sentence counts on D1 (the carrier's LINK_GPS, #26). If the page loads,
// the board is running on whatever is powering it -- that is the point.

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include "soc/gpio_struct.h"

static const int PIN_SDA = 5;      // D4
static const int PIN_SCL = 6;      // D5
static const int GPS_RX  = 2;      // D1, GPIO2
static const uint8_t BMP_ADDR = 0x77, LSM_ADDR = 0x6A;

WebServer server(80);

// Buzzer between D0 (GPIO1) and D2 (GPIO3), opposite phase -- see
// hardware/PS1240-buzzer/PS1240-buzzer.md. Chirps are the sign of life that
// does not depend on Wi-Fi: 1 at boot, 2 once the access point is up.
static void chirp(int n) {
  for (int i = 0; i < n; i++) {
    ledcAttach(1, 4000, 10); ledcAttach(3, 4000, 10);
    GPIO.func_out_sel_cfg[3].inv_sel = 1;
    ledcWrite(1, 512); ledcWrite(3, 512);
    delay(150);
    ledcWrite(1, 0); ledcWrite(3, 0);
    ledcDetach(1); ledcDetach(3);
    delay(150);
  }
}
static uint32_t gpsBytes = 0, gpsLines = 0, gpsGood = 0, gpsBad = 0;
static char line[128]; static int ll = 0;

static int readReg(uint8_t addr, uint8_t reg) {
  Wire.beginTransmission(addr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(addr, (uint8_t)1) != 1) return -1;
  return Wire.read();
}

static bool imuG(float &x, float &y, float &z) {
  Wire.beginTransmission(LSM_ADDR); Wire.write(0x28);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(LSM_ADDR, (uint8_t)6) != 6) return false;
  int16_t r[3]; for (int i = 0; i < 3; i++) { uint8_t l = Wire.read(), h = Wire.read(); r[i] = (int16_t)(h << 8 | l); }
  const float s = 0.976f / 1000.0f;            // +/-32 g: 0.976 mg/LSB
  x = r[0] * s; y = r[1] * s; z = r[2] * s; return true;
}

static void gpsPoll() {
  while (Serial1.available()) {
    char c = Serial1.read(); gpsBytes++;
    if (c == '\n') {
      line[ll] = 0;
      if (ll > 6 && line[0] == '$') {
        gpsLines++;
        uint8_t cs = 0; int i = 1; while (i < ll && line[i] != '*') cs ^= line[i++];
        if (line[i] == '*' && (uint8_t)strtol(line + i + 1, nullptr, 16) == cs) gpsGood++; else gpsBad++;
      }
      ll = 0;
    } else if (c != '\r' && ll < (int)sizeof(line) - 1) line[ll++] = c;
  }
}

static void page() {
  int bmp = readReg(BMP_ADDR, 0x00), lsm = readReg(LSM_ADDR, 0x0F);
  float x = 0, y = 0, z = 0; bool imu = imuG(x, y, z);
  String s = "<meta http-equiv=refresh content=2><pre style='font:16px monospace'>";
  s += "cam-check  uptime " + String(millis() / 1000) + " s   heap " + String(ESP.getFreeHeap()) + "\n\n";
  s += String("BMP388    0x77 chip id ") + (bmp < 0 ? String("NO ANSWER") : String(bmp, HEX)) + (bmp == 0x50 ? "   PASS" : "   FAIL") + "\n";
  s += String("LSM6DSO32 0x6A WHO_AM_I ") + (lsm < 0 ? String("NO ANSWER") : String(lsm, HEX)) + (lsm == 0x6C ? "   PASS" : "   FAIL") + "\n";
  if (imu) s += "accel g    " + String(x, 2) + " " + String(y, 2) + " " + String(z, 2) + "   |a|=" + String(sqrtf(x*x+y*y+z*z), 2) + "\n";
  s += "\nGPS on D1  bytes " + String(gpsBytes) + "  sentences " + String(gpsLines) + "  good " + String(gpsGood) + "  bad " + String(gpsBad);
  s += gpsLines ? (gpsBad == 0 ? "   PASS\n" : "   BAD SENTENCES\n") : "   NO DATA (lora board off, or LINK_GPS jumper open)\n";
  s += "</pre>";
  server.send(200, "text/html", s);
}

void setup() {
  chirp(1);                       // alive, before Wi-Fi starts
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Serial1.begin(9600, SERIAL_8N1, GPS_RX, -1);
  WiFi.mode(WIFI_AP);
  WiFi.softAP("cam-check", "12345678");
  server.on("/", page);
  server.begin();
  chirp(2);                       // access point is up
}

void loop() { server.handleClient(); gpsPoll(); }
