#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

Servo servoPan;  // GPIO 25 (<90 = Left, >90 = Right)
Servo servoTilt; // GPIO 26 (<90 = Down, >90 = Up)

const int PIN_PAN  = 25;
const int PIN_TILT = 26;

// Conservative limits to protect cardboard & servo gears
const float PAN_MIN  = 35.0f;
const float PAN_MAX  = 145.0f;
const float TILT_MIN = 65.0f;
const float TILT_MAX = 115.0f;

enum MoodType {
  MOOD_SLEEP,
  MOOD_NEUTRAL,
  MOOD_HAPPY,
  MOOD_CURIOUS
};

struct SmoothAxis {
  Servo* servo;
  float minAngle;
  float maxAngle;
  float startAngle;
  float targetAngle;
  float currentAngle;
  unsigned long moveStartMs;
  unsigned long durationMs;
  bool moving;
};

SmoothAxis panAxis  = {&servoPan,  PAN_MIN,  PAN_MAX,  90.0f, 90.0f, 90.0f, 0, 2000, false};
SmoothAxis tiltAxis = {&servoTilt, TILT_MIN, TILT_MAX, 90.0f, 90.0f, 90.0f, 0, 2000, false};

MoodType currentMood = MOOD_NEUTRAL;
unsigned long nextMoodChangeMs = 9500;
unsigned long nextRandomMoveMs = 3000;

float easeInOutSine(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return -(cos(PI * t) - 1.0f) / 2.0f;
}

float clampAngle(float angle, float minA, float maxA) {
  if (angle < minA) return minA;
  if (angle > maxA) return maxA;
  return angle;
}

void startMove(SmoothAxis &ax, float newTarget, unsigned long durationMs, unsigned long now) {
  ax.startAngle = ax.currentAngle;
  ax.targetAngle = clampAngle(newTarget, ax.minAngle, ax.maxAngle);
  ax.durationMs = max(800UL, durationMs);
  ax.moveStartMs = now;
  ax.moving = true;
}

// Single place in the entire sketch that writes to the servo
void updateAxis(SmoothAxis &ax, unsigned long now) {
  if (!ax.moving) return;

  float elapsed = (float)(now - ax.moveStartMs);
  float progress = elapsed / (float)ax.durationMs;

  if (progress >= 1.0f) {
    ax.currentAngle = ax.targetAngle;
    ax.moving = false;
  } else {
    float eased = easeInOutSine(progress);
    ax.currentAngle = ax.startAngle + (ax.targetAngle - ax.startAngle) * eased;
  }

  ax.servo->write((int)roundf(ax.currentAngle));
}

void applyMoodEntry(MoodType mood, unsigned long now) {
  currentMood = mood;

  if (mood == MOOD_SLEEP) {
    startMove(tiltAxis, 70.0f, 2200, now);
    startMove(panAxis,  90.0f, 2000, now);
    nextRandomMoveMs = now + 4800;
  } else if (mood == MOOD_NEUTRAL) {
    startMove(panAxis,  90.0f, 2000, now);
    startMove(tiltAxis, 90.0f, 2000, now);
    nextRandomMoveMs = now + 999999UL;
  } else if (mood == MOOD_HAPPY) {
    nextRandomMoveMs = now + (unsigned long)random(3000, 4800);
  } else if (mood == MOOD_CURIOUS) {
    nextRandomMoveMs = now + (unsigned long)random(1300, 2200);
  }
}

void updateMoodBehavior(unsigned long now) {
  if (now >= nextMoodChangeMs) {
    int r = random(0, 4);
    MoodType nextMood = MOOD_NEUTRAL;
    if (r == 0)      nextMood = MOOD_SLEEP;
    else if (r == 1) nextMood = MOOD_NEUTRAL;
    else if (r == 2) nextMood = MOOD_HAPPY;
    else             nextMood = MOOD_CURIOUS;

    applyMoodEntry(nextMood, now);
    nextMoodChangeMs = now + (unsigned long)random(8500, 14000);
  }

  if (currentMood == MOOD_SLEEP) {
    if (!tiltAxis.moving && now >= nextRandomMoveMs) {
      float nodTarget = (random(0, 2) == 0) ? 68.0f : 75.0f;
      startMove(tiltAxis, nodTarget, 2200, now);
      nextRandomMoveMs = now + (unsigned long)random(4500, 7000);
    }
  } else if (currentMood == MOOD_NEUTRAL) {
    // Intentionally no rotation in Neutral mood
  } else if (currentMood == MOOD_HAPPY) {
    if (!panAxis.moving && !tiltAxis.moving && now >= nextRandomMoveMs) {
      float targetPan  = (float)random(60, 121);
      float targetTilt = (float)random(82, 104);
      startMove(panAxis,  targetPan,  2000, now);
      startMove(tiltAxis, targetTilt, 1800, now);
      nextRandomMoveMs = now + (unsigned long)random(3200, 5000);
    }
  } else if (currentMood == MOOD_CURIOUS) {
    if (!panAxis.moving && !tiltAxis.moving && now >= nextRandomMoveMs) {
      float targetPan  = (float)random(42, 139);
      float targetTilt = (float)random(72, 112);
      startMove(panAxis,  targetPan,  1700, now);
      startMove(tiltAxis, targetTilt, 1600, now);
      nextRandomMoveMs = now + (unsigned long)random(1300, 2200);
    }
  }
}

bool isBlinking = false;
unsigned long blinkStartMs = 0;
unsigned long nextBlinkMs = 2500;

void updateBlink(unsigned long now) {
  if (currentMood == MOOD_SLEEP) {
    isBlinking = false;
    return;
  }

  if (!isBlinking && now >= nextBlinkMs) {
    isBlinking = true;
    blinkStartMs = now;
  }
  if (isBlinking && (now - blinkStartMs >= 140)) {
    isBlinking = false;
    nextBlinkMs = now + (unsigned long)random(2400, 5000);
  }
}

void drawHappyArcEye(int cx, int cy, int radius) {
  for (int dx = -radius; dx <= radius; dx++) {
    float norm = (float)dx / (float)radius;
    int dy = -(int)roundf((1.0f - norm * norm) * 6.0f);
    display.drawPixel(cx + dx, cy + dy, SSD1306_WHITE);
    display.drawPixel(cx + dx, cy + dy + 1, SSD1306_WHITE);
  }
}

void drawCompanionFace() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(2, 2);
  display.print("MOOD: ");
  if (currentMood == MOOD_SLEEP)        display.print("SLEEP");
  else if (currentMood == MOOD_HAPPY)   display.print("HAPPY");
  else if (currentMood == MOOD_CURIOUS) display.print("CURIOUS");
  else                                  display.print("NEUTRAL");

  // Pan: <90 = Left (-X), >90 = Right (+X)
  // Tilt: <90 = Down (+Y on screen), >90 = Up (-Y on screen)
  float panNorm  = (panAxis.currentAngle - 90.0f) / 55.0f;
  float tiltNorm = (tiltAxis.currentAngle - 90.0f) / 25.0f;
  int lookX = (int)roundf(constrain(panNorm,  -1.0f, 1.0f) * 8.0f);
  int lookY = (int)roundf(-constrain(tiltNorm, -1.0f, 1.0f) * 4.0f);

  const int eyeW = 24;
  const int eyeH = (currentMood == MOOD_CURIOUS) ? 24 : 22;
  const int leftEyeX  = 26;
  const int rightEyeX = 78;
  const int eyeY      = (currentMood == MOOD_SLEEP) ? 25 : ((currentMood == MOOD_CURIOUS) ? 21 : 22);

  if (currentMood == MOOD_SLEEP) {
    display.drawFastHLine(leftEyeX,  eyeY + 6, eyeW, SSD1306_WHITE);
    display.drawFastHLine(rightEyeX, eyeY + 6, eyeW, SSD1306_WHITE);
    display.drawPixel(leftEyeX + 2,  eyeY + 7, SSD1306_WHITE);
    display.drawPixel(rightEyeX + eyeW - 3, eyeY + 7, SSD1306_WHITE);

    int mouthX = 58;
    int mouthY = 51;
    display.drawFastHLine(mouthX, mouthY, 12, SSD1306_WHITE);

    int droolPhase = (millis() / 450) % 4;
    int droolX = mouthX + 10;
    int droolY = mouthY + 2 + droolPhase;
    display.fillCircle(droolX, droolY, (droolPhase >= 2) ? 2 : 1, SSD1306_WHITE);
    if (droolPhase == 3) {
      display.drawPixel(droolX, droolY + 3, SSD1306_WHITE);
    }
  } else {
    if (isBlinking) {
      display.drawFastHLine(leftEyeX,  eyeY + eyeH / 2, eyeW, SSD1306_WHITE);
      display.drawFastHLine(rightEyeX, eyeY + eyeH / 2, eyeW, SSD1306_WHITE);
    } else if (currentMood == MOOD_HAPPY) {
      drawHappyArcEye(leftEyeX  + eyeW / 2 + lookX / 2, eyeY + eyeH / 2 + lookY / 2, 11);
      drawHappyArcEye(rightEyeX + eyeW / 2 + lookX / 2, eyeY + eyeH / 2 + lookY / 2, 11);
    } else {
      display.drawRoundRect(leftEyeX,  eyeY, eyeW, eyeH, 5, SSD1306_WHITE);
      display.drawRoundRect(rightEyeX, eyeY, eyeW, eyeH, 5, SSD1306_WHITE);

      const int pupilSize = (currentMood == MOOD_CURIOUS) ? 9 : 8;
      int pxL = constrain(leftEyeX  + (eyeW - pupilSize) / 2 + lookX, leftEyeX + 2,  leftEyeX + eyeW - pupilSize - 2);
      int pxR = constrain(rightEyeX + (eyeW - pupilSize) / 2 + lookX, rightEyeX + 2, rightEyeX + eyeW - pupilSize - 2);
      int py  = constrain(eyeY      + (eyeH - pupilSize) / 2 + lookY, eyeY + 2,      eyeY + eyeH - pupilSize - 2);

      display.fillRect(pxL, py, pupilSize, pupilSize, SSD1306_WHITE);
      display.fillRect(pxR, py, pupilSize, pupilSize, SSD1306_WHITE);
    }

    int mouthX = 56 + lookX / 2;
    int mouthY = 54 + lookY / 2;
    if (currentMood == MOOD_HAPPY) {
      display.drawFastHLine(mouthX - 2, mouthY, 20, SSD1306_WHITE);
      display.drawPixel(mouthX - 3, mouthY - 1, SSD1306_WHITE);
      display.drawPixel(mouthX - 4, mouthY - 2, SSD1306_WHITE);
      display.drawPixel(mouthX + 18, mouthY - 1, SSD1306_WHITE);
      display.drawPixel(mouthX + 19, mouthY - 2, SSD1306_WHITE);
    } else if (currentMood == MOOD_CURIOUS) {
      display.drawCircle(mouthX + 8, mouthY, 3, SSD1306_WHITE);
    } else {
      display.drawFastHLine(mouthX, mouthY, 16, SSD1306_WHITE);
      display.drawPixel(mouthX - 1, mouthY - 1, SSD1306_WHITE);
      display.drawPixel(mouthX + 16, mouthY - 1, SSD1306_WHITE);
    }
  }

  display.display();
}

unsigned long lastUiMs = 0;

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  servoPan.attach(PIN_PAN, 500, 2400);
  servoTilt.attach(PIN_TILT, 500, 2400);

  // Initialize angles cleanly without jumping via servo.write(), then ease smoothly to 90 deg
  panAxis.currentAngle  = 90.0f;
  tiltAxis.currentAngle = 90.0f;
  unsigned long bootNow = millis();
  startMove(panAxis,  90.0f, 2200, bootNow);
  startMove(tiltAxis, 90.0f, 2200, bootNow);

  while (panAxis.moving || tiltAxis.moving) {
    unsigned long stepNow = millis();
    updateAxis(panAxis, stepNow);
    updateAxis(tiltAxis, stepNow);
    delay(15);
  }

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    while (true) {
      delay(500);
    }
  }

  unsigned long now = millis();
  nextBlinkMs = now + 2000;
  nextMoodChangeMs = now + 9500;
  applyMoodEntry(MOOD_NEUTRAL, now);
  drawCompanionFace();
}

void loop() {
  unsigned long now = millis();
  updateMoodBehavior(now);
  updateAxis(panAxis, now);
  updateAxis(tiltAxis, now);
  updateBlink(now);

  if (now - lastUiMs >= 45) {
    lastUiMs = now;
    drawCompanionFace();
  }

  delay(10);
}
