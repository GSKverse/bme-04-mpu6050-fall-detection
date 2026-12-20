/*
 * Wearable Fall-Detection System (MPU-6050)
 * -----------------------------------------
 * Three-stage detector running at 100 Hz on raw accelerometer/gyro data
 * read directly over I2C (no library):
 *   1. FREE-FALL  : |a| < 0.4 g for >= 60 ms
 *   2. IMPACT     : |a| > 2.5 g within 1 s of free-fall
 *   3. LIE-STILL  : orientation changed > 60 deg and low motion for 2 s
 * A confirmed fall sounds an alarm; the wearer has 15 s to cancel
 * before an ALERT message is sent (ready for a GSM/Bluetooth module).
 * Educational prototype - not a medical device.
 * Author: Gudipudi Sravan Kumar | MIT License
 */
#include <Wire.h>

const uint8_t MPU = 0x68, PIN_BUZZ = 6, PIN_CANCEL = 2, PIN_LED = 13;
const float FREEFALL_G = 0.4, IMPACT_G = 2.5, STILL_DPS = 20.0;

enum Stage : uint8_t { IDLE, FREEFALL, IMPACT_WAIT, STILL_CHECK, ALARM };
Stage stage = IDLE;
unsigned long stageStart = 0, ffStart = 0;
float ax, ay, az, gx, gy, gz;
float refX, refY, refZ;                        // gravity direction before the fall

void mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU); Wire.write(reg); Wire.write(val); Wire.endTransmission();
}

void readMPU() {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)14);
  int16_t r[7];
  for (uint8_t i = 0; i < 7; i++) r[i] = (Wire.read() << 8) | Wire.read();
  ax = r[0] / 4096.0; ay = r[1] / 4096.0; az = r[2] / 4096.0;   // +/-8 g range
  gx = r[4] / 65.5;   gy = r[5] / 65.5;   gz = r[6] / 65.5;     // +/-500 dps range
}

float angleFromRef() {
  float dot = ax * refX + ay * refY + az * refZ;
  float n1 = sqrt(ax * ax + ay * ay + az * az), n2 = sqrt(refX * refX + refY * refY + refZ * refZ);
  return acos(constrain(dot / (n1 * n2), -1.0, 1.0)) * 57.2958;
}

void go(Stage s) { stage = s; stageStart = millis(); }

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
  mpuWrite(0x6B, 0x00);   // wake up
  mpuWrite(0x1C, 0x10);   // accel +/-8 g
  mpuWrite(0x1B, 0x08);   // gyro +/-500 dps
  mpuWrite(0x1A, 0x03);   // DLPF 44 Hz
  pinMode(PIN_BUZZ, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_CANCEL, INPUT_PULLUP);
  readMPU(); refX = ax; refY = ay; refZ = az;
  Serial.println(F("time_ms,acc_g,gyro_dps,stage"));
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last < 10) return;            // 100 Hz
  last = millis();
  readMPU();
  float a = sqrt(ax * ax + ay * ay + az * az);
  float g = sqrt(gx * gx + gy * gy + gz * gz);
  unsigned long t = millis() - stageStart;

  switch (stage) {
    case IDLE:
      if (a > 0.8 && a < 1.2 && g < STILL_DPS) { refX = ax; refY = ay; refZ = az; }  // upright reference
      if (a < FREEFALL_G) { if (!ffStart) ffStart = millis(); }
      else ffStart = 0;
      if (ffStart && millis() - ffStart >= 60) { ffStart = 0; go(IMPACT_WAIT); }
      break;
    case IMPACT_WAIT:
      if (a > IMPACT_G) go(STILL_CHECK);
      else if (t > 1000) go(IDLE);
      break;
    case STILL_CHECK:
      if (t < 500) break;                      // let the body settle
      if (g > STILL_DPS * 3) { go(IDLE); break; }   // wearer is moving normally
      if (t > 2500) { if (angleFromRef() > 60) go(ALARM); else go(IDLE); }
      break;
    case ALARM:
      digitalWrite(PIN_LED, (millis() / 200) % 2);
      if ((millis() / 400) % 2) tone(PIN_BUZZ, 3000); else noTone(PIN_BUZZ);
      if (digitalRead(PIN_CANCEL) == LOW) {
        noTone(PIN_BUZZ); digitalWrite(PIN_LED, LOW);
        Serial.println(F("# fall alarm cancelled by wearer"));
        go(IDLE);
      } else if (t > 15000) {
        Serial.println(F("ALERT: FALL DETECTED - NO RESPONSE"));   // hook GSM/BT here
        go(IDLE);
        noTone(PIN_BUZZ);
      }
      break;
    default: break;
  }
  static uint8_t n = 0;
  if (++n % 5 == 0) {
    Serial.print(millis()); Serial.print(','); Serial.print(a, 2); Serial.print(',');
    Serial.print(g, 1); Serial.print(','); Serial.println(stage);
  }
}
