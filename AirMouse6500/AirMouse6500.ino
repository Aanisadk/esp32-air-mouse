#include <Wire.h>
#include <BleMouse.h>
#include <math.h>

const uint8_t sensor = 0x68;
bool readRegisters(uint8_t reg, uint8_t *data, uint8_t count) {
  Wire.beginTransmission(sensor);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(sensor, count) != count) return false;
  for (byte i = 0; i < count; i++) data[i] = Wire.read();
  return true;
}

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(sensor);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readGyro(float &y, float &z) {
  uint8_t data[4];
  if (!readRegisters(0x45, data, 4)) return false; // Y and Z, high byte first
  const float scale = 0.01745329252f / 65.5f; // +/-500 deg/s to rad/s
  y = int16_t((data[0] << 8) | data[1]) * scale;
  z = int16_t((data[2] << 8) | data[3]) * scale;
  return true;
}

BleMouse mouse("DIY Air Mouse", "ESP32");
const byte ledPin = 23;
const byte pins[] = {25, 26, 27, 33}; // Left, right, scroll up, scroll down
const float sensitivity = 850.0f;
const float deadZone = 0.025f; // Gyroscope readings are in radians/second.

struct Button {
  bool raw;
  bool down;
  bool changed;
  unsigned long rawChangedAt;
};
Button buttons[4] = {};
unsigned long scrolledAt[2] = {};
unsigned long flashStarted = 0, lastSample = 0;
bool flashing = false, previouslyConnected = false;
float biasY = 0, biasZ = 0, fractionX = 0, fractionY = 0;

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  for (byte pin : pins) pinMode(pin, INPUT_PULLUP);

  Wire.begin(21, 22, 100000);
  delay(200);
  uint8_t id = 0;
  if (!readRegisters(0x75, &id, 1) || id != 0x70) {
    Serial.printf("Expected chip ID 0x70 at 0x68, read 0x%02X. Reset to retry.\n", id);
    while (true) delay(1000);
  }
  if (!writeRegister(0x6B, 0x01) || !writeRegister(0x6C, 0) ||
      !writeRegister(0x1A, 0x04) || !writeRegister(0x1B, 0x08)) {
    Serial.println("Gyro configuration failed. Reset to retry.");
    while (true) delay(1000);
  }
  Serial.println("Gyro ID 0x70 found. Keep still for three seconds.");
  delay(500);
  for (int i = 0; i < 200; i++) {
    float y, z;
    if (!readGyro(y, z)) {
      Serial.println("Gyro calibration read failed. Reset to retry.");
      while (true) delay(1000);
    }
    biasY += y;
    biasZ += z;
    delay(10);
  }
  biasY /= 200;
  biasZ /= 200;
  mouse.begin();
  Serial.println("Ready. Pair DIY Air Mouse.");
}

bool readButtons(unsigned long now) {
  bool anyDown = false;
  for (int i = 0; i < 4; i++) {
    Button &button = buttons[i];
    bool raw = digitalRead(pins[i]) == LOW;
    if (raw != button.raw) {
      button.raw = raw;
      button.rawChangedAt = now;
    }
    button.changed = raw != button.down && now - button.rawChangedAt >= 20;
    if (button.changed) button.down = raw;
    anyDown |= button.down;
  }
  return anyDown;
}

int cursorStep(float rate, float seconds, float &fraction) {
  if (fabsf(rate) < deadZone) {
    fraction = 0;
    return 0;
  }
  float distance = rate * sensitivity * seconds + fraction;
  int whole = (int)distance;
  fraction = distance - whole;
  return constrain(whole, -127, 127);
}

void loop() {
  unsigned long now = millis();
  bool anyDown = readButtons(now);
  bool connected = mouse.isConnected();
  bool first = connected && !previouslyConnected;
  previouslyConnected = connected;
  if (first) {
    flashStarted = now;
    flashing = true;
    lastSample = micros();
  }
  if (!connected || now - flashStarted >= 1000) flashing = false;
  digitalWrite(ledPin, flashing || anyDown ? HIGH : LOW);
  if (!connected) {
    fractionX = fractionY = 0;
    delay(5);
    return;
  }

  for (int i = 0; i < 2; i++) {
    if (!buttons[i].changed && !first) continue;
    byte mask = i == 0 ? MOUSE_LEFT : MOUSE_RIGHT;
    if (buttons[i].down) mouse.press(mask);
    else mouse.release(mask);
  }
  for (int i = 2; i < 4; i++) {
    if (buttons[i].down &&
        (buttons[i].changed || first || now - scrolledAt[i - 2] >= 180)) {
      mouse.move(0, 0, i == 2 ? 1 : -1);
      scrolledAt[i - 2] = now;
    }
  }

  unsigned long sample = micros();
  float seconds = (sample - lastSample) / 1000000.0f;
  lastSample = sample;
  if (seconds > 0.05f) seconds = 0.05f;
  float y, z;
  if (!readGyro(y, z)) {
    delay(8);
    return;
  }
  int dx = cursorStep(-(z - biasZ), seconds, fractionX);
  int dy = cursorStep(y - biasY, seconds, fractionY);
  if (dx || dy) mouse.move(dx, dy);
  delay(8);
}
