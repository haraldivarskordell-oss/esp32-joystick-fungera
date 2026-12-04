
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1351.h>
#include <SPI.h>
#include <Wire.h>
#include <Modulino.h>

// ==================================================
// PINS
// ==================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 96

#define SCLK_PIN 18
#define MOSI_PIN 23
#define CS_PIN 5
#define DC_PIN 15
#define RST_PIN 4

#define BUTTON_SLEEP 32  // Enda fysiska knappen: vila/väckning
#define JOYSTICK_SDA 21
#define JOYSTICK_SCL 22

#define TRIG_PIN 14
#define ECHO_PIN 34

#define BUZZER_PIN 13

ModulinoJoystick joystick;

bool joystickReady = false;
bool joystickWasPressed = false;
int lastJoystickDirection = 0;
const int JOYSTICK_THRESHOLD = 45;

Adafruit_SSD1351 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &SPI,
  CS_PIN, DC_PIN, RST_PIN
);

// ==================================================
// CLOCK
// ==================================================

int hours = 9;
int minutes = 40;
int seconds = 0;

unsigned long lastSecond = 0;

// ==================================================
// PAGES
// ==================================================

int background = 0;

bool settingTime = false;
bool settingMinutes = false;
bool sleepMode = false;

// 0 = Sunrise, 1 = Night, 2 = Sunset, 3 = Snake, 4 = Distance

// ==================================================
// JOYSTICK + SLEEP BUTTON
// ==================================================


// ==================================================
// DISTANCE SENSOR
// ==================================================

float distanceCM = -1;

unsigned long lastDistanceRead = 0;
const unsigned long distanceInterval = 100;

int lastDisplayedDistance = -999;

// ==================================================
// SOUND
// ==================================================

bool soundEnabled = false;

// ==================================================
// SNAKE
// ==================================================

const int CELL = 4;
const int GRID_W = 32;
const int GRID_H = 20;
const int MAX_SNAKE = 150;

int snakeX[MAX_SNAKE];
int snakeY[MAX_SNAKE];

int snakeLength = 5;

int foodX = 15;
int foodY = 10;

enum Direction {
  UP,
  DOWN,
  LEFT,
  RIGHT
};

Direction snakeDirection = RIGHT;

// Queue for upcoming turns
Direction directionQueue[4];
int directionQueueCount = 0;

bool snakeStarted = false;
bool snakeGameOver = false;

int snakeScore = 0;

unsigned long lastSnakeMove = 0;
unsigned long snakeSpeed = 180;

// ==================================================
// JOYSTICK INPUT
// ==================================================

int readJoystickDirection(int8_t x, int8_t y) {
  // 0 = neutral, 1 = right, 2 = left, 3 = up, 4 = down
  if (abs(x) < JOYSTICK_THRESHOLD && abs(y) < JOYSTICK_THRESHOLD) return 0;
  if (abs(x) >= abs(y)) return (x > 0) ? 1 : 2;
  return (y > 0) ? 4 : 3;
}

void handleSnakeJoystick(int direction) {
  if (!snakeStarted || snakeGameOver) return;
  if (direction == 1) queueDirection(RIGHT);
  if (direction == 2) queueDirection(LEFT);
  if (direction == 3) queueDirection(DOWN);
  if (direction == 4) queueDirection(UP);
}



void handleJoystickClick() {
  if (background == 3) {
    if (!snakeStarted || snakeGameOver) startSnake();
    return;
  }

  if (background == 4) {
    soundEnabled = !soundEnabled;
    if (!soundEnabled) noTone(BUZZER_PIN);
    updateSoundStatus();
    return;
  }

  if (!settingTime) {
    enterSetting();
  } else if (!settingMinutes) {
    settingMinutes = true;
    showBackground();
  } else {
    saveSetting();
  }
}

void handleJoystickDirection(int direction) {
  if (background == 3) {
    handleSnakeJoystick(direction);
    return;
  }

  if (settingTime) {
    if (direction == 1) increaseTime();
    if (direction == 2) decreaseTime();
    return;
  }

  if (direction == 1) nextPage();
  if (direction == 2) previousPage();
}

// ==================================================
// BACKGROUNDS
// ==================================================

void drawSunrise() {

  display.fillScreen(0x300A);

  display.fillRect(0, 25, 128, 20, 0x500F);
  display.fillRect(0, 45, 128, 20, 0xF9A0);
  display.fillRect(0, 65, 128, 31, 0xFD20);

  display.fillCircle(64, 61, 19, 0xFFE0);

  display.fillTriangle(
    0, 88, 35, 62, 75, 88, 0x5008
  );

  display.fillTriangle(
    55, 88, 100, 60, 128, 88, 0x4007
  );

  display.fillRect(0, 88, 128, 8, 0x2005);
}

void drawNight() {

  display.fillScreen(0x0005);

  for (int i = 0; i < 40; i++) {

    int x = (i * 37 + 13) % 128;
    int y = (i * 19 + 30) % 65;

    display.drawPixel(x, y, 0xFFFF);
  }

  display.fillCircle(95, 48, 15, 0xFFE0);
  display.fillCircle(102, 42, 14, 0x0005);

  display.fillTriangle(
    0, 88, 40, 55, 85, 88, 0x3010
  );

  display.fillTriangle(
    50, 88, 95, 60, 128, 88, 0x200F
  );

  display.fillRect(0, 88, 128, 8, 0x100A);
}

void drawSunset() {

  display.fillScreen(0x780F);

  display.fillRect(0, 25, 128, 20, 0xF800);
  display.fillRect(0, 45, 128, 20, 0xF980);
  display.fillRect(0, 65, 128, 31, 0xFD20);

  display.fillCircle(64, 61, 20, 0xFFE0);

  display.fillTriangle(
    0, 88, 40, 55, 80, 88, 0x3008
  );

  display.fillTriangle(
    45, 88, 100, 60, 128, 88, 0x2007
  );

  display.fillRect(0, 88, 128, 8, 0x1005);
}

// ==================================================
// CLOCK DISPLAY
// ==================================================

void drawClock(bool clearStrip = false) {
  if (clearStrip) {
    display.fillRect(0, 0, 128, 25, 0x0000);
  }

  display.setTextColor(0xFFFF, 0x0000);
  display.setTextSize(2);

  char timeText[9];
  snprintf(timeText, sizeof(timeText), "%02d:%02d:%02d",
           hours, minutes, seconds);

  display.setCursor(10, 5);
  display.print(timeText);
}

void drawSettingText() {

  display.fillRect(0, 25, 128, 15, 0x0000);

  display.setTextSize(1);
  display.setTextColor(0xFFFF);

  display.setCursor(5, 28);

  display.print(
    settingMinutes ? "SET MINUTES" : "SET HOURS"
  );

  display.setCursor(90, 28);
  display.print("X: +/- CLICK: NEXT");
}

// ==================================================
// DISTANCE DISPLAY
// ==================================================

void updateSoundStatus() {

  display.fillRect(15, 44, 98, 9, 0x0010);

  display.setTextSize(1);

  display.setTextColor(
    soundEnabled ? 0x07E0 : 0xF800
  );

  display.setCursor(19, 44);

  display.print(
    soundEnabled ? "SOUND: ON" : "SOUND: OFF"
  );
}

void drawDistancePage() {

  display.fillScreen(0x0010);

  display.drawRoundRect(
    5, 5, 118, 86, 8, 0x07FF
  );

  display.setTextColor(0xFFFF);
  display.setTextSize(2);

  display.setCursor(15, 17);
  display.print("DISTANCE");

  display.drawFastHLine(15, 43, 98, 0x07FF);

  display.setTextSize(3);
  display.setTextColor(0xFFE0);

  display.setCursor(12, 53);
  display.print("---");

  display.setTextSize(2);
  display.setTextColor(0x07FF);

  display.setCursor(83, 59);
  display.print("cm");

  display.setTextSize(1);
  display.setTextColor(0xFFFF);

  display.setCursor(19, 80);
  display.print("HC-SR04 SENSOR");

  lastDisplayedDistance = -999;

  updateSoundStatus();
}

void updateDistanceNumber() {

  int currentDistance =
    (distanceCM < 0) ? -1 : (int)(distanceCM + 0.5);

  if (currentDistance == lastDisplayedDistance) {
    return;
  }

  lastDisplayedDistance = currentDistance;

  display.fillRect(8, 50, 74, 30, 0x0010);

  display.setTextSize(3);
  display.setTextColor(0xFFE0);
  display.setCursor(12, 53);

  if (currentDistance < 0) {
    display.print("---");
  } else {
    display.print(currentDistance);
  }
}

// ==================================================
// SENSOR CONTROL
// ==================================================

void stopDistanceSensor() {

  digitalWrite(TRIG_PIN, LOW);

  distanceCM = -1;

  lastDisplayedDistance = -999;

  noTone(BUZZER_PIN);
}

void measureDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(
    ECHO_PIN, HIGH, 30000
  );

  if (duration == 0) {
    distanceCM = -1;
    return;
  }

  float newDistance = duration * 0.0343 / 2.0;

  if (newDistance < 2 || newDistance > 400) {
    distanceCM = -1;
  } else {
    distanceCM = newDistance;
  }
}

// ==================================================
// BUZZER
// ==================================================

void updateBuzzer(unsigned long now) {

  static float smoothDistance = -1;
  static int lastFrequency = 0;
  static unsigned long lastUpdate = 0;

  if (
    background != 4 ||
    !soundEnabled ||
    distanceCM < 0 ||
    distanceCM > 100 ||
    sleepMode
  ) {

    noTone(BUZZER_PIN);

    smoothDistance = -1;
    lastFrequency = 0;

    return;
  }

  if (smoothDistance < 0) {
    smoothDistance = distanceCM;
  } else {
    smoothDistance =
      smoothDistance * 0.85 +
      distanceCM * 0.15;
  }

  if (now - lastUpdate < 40) {
    return;
  }

  lastUpdate = now;

  int frequency = map(
    constrain((int)smoothDistance, 5, 100),
    5, 100,
    2500, 400
  );

  if (abs(frequency - lastFrequency) >= 5) {

    tone(BUZZER_PIN, frequency);

    lastFrequency = frequency;
  }
}

// ==================================================
// SNAKE: DIRECTION QUEUE
// ==================================================

bool isOpposite(Direction a, Direction b) {

  return
    (a == UP && b == DOWN) ||
    (a == DOWN && b == UP) ||
    (a == LEFT && b == RIGHT) ||
    (a == RIGHT && b == LEFT);
}

void clearDirectionQueue() {
  directionQueueCount = 0;
}

void queueDirection(Direction newDirection) {

  Direction lastDirection = snakeDirection;

  if (directionQueueCount > 0) {
    lastDirection =
      directionQueue[directionQueueCount - 1];
  }

  if (isOpposite(lastDirection, newDirection)) {
    return;
  }

  if (lastDirection == newDirection) {
    return;
  }

  if (directionQueueCount >= 4) {
    return;
  }

  directionQueue[directionQueueCount] = newDirection;
  directionQueueCount++;
}

void applyQueuedDirection() {

  if (directionQueueCount <= 0) {
    return;
  }

  snakeDirection = directionQueue[0];

  for (int i = 0; i < directionQueueCount - 1; i++) {
    directionQueue[i] = directionQueue[i + 1];
  }

  directionQueueCount--;
}

// ==================================================
// SNAKE GAME
// ==================================================

void placeFood() {

  bool occupied;

  do {

    occupied = false;

    foodX = random(0, GRID_W);
    foodY = random(0, GRID_H);

    for (int i = 0; i < snakeLength; i++) {

      if (
        snakeX[i] == foodX &&
        snakeY[i] == foodY
      ) {
        occupied = true;
        break;
      }
    }

  } while (occupied);
}

void drawSnakeScreen() {

  display.fillScreen(0x0000);

  display.setTextSize(1);
  display.setTextColor(0xFFFF);

  display.setCursor(3, 2);
  display.print("SNAKE");

  display.setCursor(83, 2);
  display.print("SCORE:");
  display.print(snakeScore);

  display.drawRect(0, 13, 128, 83, 0x07E0);

  display.fillRect(
    1 + foodX * CELL,
    14 + foodY * CELL,
    CELL - 1,
    CELL - 1,
    0xF800
  );

  for (int i = 0; i < snakeLength; i++) {

    uint16_t color =
      (i == 0) ? 0x07E0 : 0x05A0;

    display.fillRect(
      1 + snakeX[i] * CELL,
      14 + snakeY[i] * CELL,
      CELL - 1,
      CELL - 1,
      color
    );
  }
}

void startSnake() {

  snakeLength = 5;
  snakeScore = 0;

  snakeDirection = RIGHT;
  clearDirectionQueue();

  snakeSpeed = 180;

  snakeGameOver = false;
  snakeStarted = true;

  for (int i = 0; i < snakeLength; i++) {
    snakeX[i] = 12 - i;
    snakeY[i] = 10;
  }

  placeFood();

  lastSnakeMove = millis();

  drawSnakeScreen();
}

void drawSnakeMenu() {

  display.fillScreen(0x0000);

  display.setTextSize(3);
  display.setTextColor(0x07E0);

  display.setCursor(20, 8);
  display.print("SNAKE");

  display.setTextSize(1);
  display.setTextColor(0xFFFF);

  display.setCursor(8, 42);
  display.print("PUSH = START");

  display.setCursor(8, 54);
  display.print("JOYSTICK = MOVE");

  display.setCursor(8, 66);
  display.print("PUSH = SELECT");

  display.setCursor(8, 80);
  display.print("32 = SLEEP");
}

void drawSnakeGameOver() {

  display.fillScreen(0x0000);

  display.setTextSize(2);
  display.setTextColor(0xF800);

  display.setCursor(8, 15);
  display.print("GAME OVER");

  display.setTextSize(1);
  display.setTextColor(0xFFFF);

  display.setCursor(32, 45);
  display.print("SCORE: ");
  display.print(snakeScore);

  display.setCursor(17, 68);
  display.print("PUSH = PLAY AGAIN");

  display.setCursor(17, 82);
  display.print("32 = SLEEP");
}

void moveSnake() {

  applyQueuedDirection();

  int newX = snakeX[0];
  int newY = snakeY[0];

  if (snakeDirection == UP) newY--;
  if (snakeDirection == DOWN) newY++;
  if (snakeDirection == LEFT) newX--;
  if (snakeDirection == RIGHT) newX++;

  // Wall collision
  if (
    newX < 0 ||
    newX >= GRID_W ||
    newY < 0 ||
    newY >= GRID_H
  ) {

    snakeGameOver = true;
    clearDirectionQueue();
    drawSnakeGameOver();
    return;
  }

  bool eating =
    (newX == foodX && newY == foodY);

  int checkLength =
    eating ? snakeLength : snakeLength - 1;

  // Self collision
  for (int i = 0; i < checkLength; i++) {

    if (
      snakeX[i] == newX &&
      snakeY[i] == newY
    ) {

      snakeGameOver = true;
      clearDirectionQueue();
      drawSnakeGameOver();
      return;
    }
  }

  if (eating && snakeLength < MAX_SNAKE) {

    snakeLength++;
    snakeScore += 10;

    if (snakeSpeed > 75) {
      snakeSpeed -= 5;
    }

    placeFood();
  }

  for (int i = snakeLength - 1; i > 0; i--) {

    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  snakeX[0] = newX;
  snakeY[0] = newY;

  drawSnakeScreen();
}

void updateSnake(unsigned long now) {

  if (!snakeStarted || snakeGameOver) {
    return;
  }

  if (now - lastSnakeMove >= snakeSpeed) {

    lastSnakeMove = now;

    moveSnake();
  }
}

// ==================================================
// SHOW PAGE
// ==================================================

void showBackground() {

  if (background == 0) {

    drawSunrise();
    drawClock(true);

    if (settingTime) drawSettingText();

  } else if (background == 1) {

    drawNight();
    drawClock(true);

    if (settingTime) drawSettingText();

  } else if (background == 2) {

    drawSunset();
    drawClock(true);

    if (settingTime) drawSettingText();

  } else if (background == 3) {

    if (!snakeStarted) {
      drawSnakeMenu();
    } else if (snakeGameOver) {
      drawSnakeGameOver();
    } else {
      drawSnakeScreen();
    }

  } else {

    drawDistancePage();
    updateDistanceNumber();
  }
}

// ==================================================
// TIME SETTING
// ==================================================

void increaseTime() {

  if (settingMinutes) {
    minutes = (minutes + 1) % 60;
  } else {
    hours = (hours + 1) % 24;
  }

  seconds = 0;

  showBackground();
}

void decreaseTime() {

  if (settingMinutes) {
    minutes = (minutes + 59) % 60;
  } else {
    hours = (hours + 23) % 24;
  }

  seconds = 0;

  showBackground();
}

void enterSetting() {

  settingTime = true;
  settingMinutes = false;

  seconds = 0;

  showBackground();
}

void saveSetting() {

  settingTime = false;
  settingMinutes = false;

  lastSecond = millis();

  showBackground();
}

// ==================================================
// PAGE ACTIONS
// ==================================================

void nextPage() {
  if (settingTime) return;
  int oldPage = background;
  background = (background + 1) % 5;
  if (oldPage == 4) {
    stopDistanceSensor();
    soundEnabled = false;
  }
  if (background == 3) {
    snakeStarted = false;
    snakeGameOver = false;
    clearDirectionQueue();
  }
  showBackground();
}

void previousPage() {
  if (settingTime) return;
  int oldPage = background;
  background = (background + 4) % 5;
  if (oldPage == 4) {
    stopDistanceSensor();
    soundEnabled = false;
  }
  if (background == 3) {
    snakeStarted = false;
    snakeGameOver = false;
    clearDirectionQueue();
  }
  showBackground();
}

// ==================================================
// SLEEP
// ==================================================

void enterSleepMode() {

  sleepMode = true;

  soundEnabled = false;

  noTone(BUZZER_PIN);

  if (background == 4) {
    stopDistanceSensor();
  }

  display.fillScreen(0x0000);
}

void wakeUp() {

  sleepMode = false;

  lastSecond = millis();

  showBackground();
}

// ==================================================
// CLOCK UPDATE
// ==================================================

void updateClock(unsigned long now) {

  if (settingTime) {
    return;
  }

  while (now - lastSecond >= 1000) {

    lastSecond += 1000;

    seconds++;

    if (seconds >= 60) {
      seconds = 0;
      minutes++;
    }

    if (minutes >= 60) {
      minutes = 0;
      hours++;
    }

    if (hours >= 24) {
      hours = 0;
    }

    if (background >= 0 && background <= 2 && !sleepMode) {
      drawClock();
    }
  }
}

// ==================================================
// SETUP
// ==================================================

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_SLEEP, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  SPI.begin(SCLK_PIN, -1, MOSI_PIN, CS_PIN);
  display.begin();
  display.setRotation(0);

  // Modulino Joystick uses I2C. ESP32 default pins are set explicitly.
  Wire.begin(JOYSTICK_SDA, JOYSTICK_SCL);
  Modulino.begin();
  joystickReady = joystick.begin();

  if (joystickReady) {
    joystick.setDeadZone(26);
    Serial.println("Modulino Joystick ready");
  } else {
    Serial.println("WARNING: Modulino Joystick not detected");
  }

  randomSeed(analogRead(35));
  showBackground();
  lastSecond = millis();
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {
  unsigned long now = millis();

  // The only physical button is GPIO32: press to sleep, press again to wake.
  static bool sleepButtonLast = HIGH;
  static unsigned long sleepButtonChangedAt = 0;
  bool sleepReading = digitalRead(BUTTON_SLEEP);
  if (sleepReading != sleepButtonLast) {
    sleepButtonLast = sleepReading;
    sleepButtonChangedAt = now;
  }
  static bool sleepButtonStable = HIGH;
  if (now - sleepButtonChangedAt >= 35 && sleepReading != sleepButtonStable) {
    sleepButtonStable = sleepReading;
    if (sleepButtonStable == LOW) {
      if (sleepMode) wakeUp();
      else enterSleepMode();
    }
  }

  if (sleepMode) {
    updateClock(now);
    return;
  }

  // Read joystick continuously; actions are triggered on direction changes.
  if (joystickReady) {
    joystick.update();
    int8_t joyX = joystick.getX();
    int8_t joyY = joystick.getY();
    int direction = readJoystickDirection(joyX, joyY);

    if (direction != 0 && direction != lastJoystickDirection) {
      handleJoystickDirection(direction);
    }
    lastJoystickDirection = direction;

    bool pressed = (joystick.isPressed() == HIGH);
    if (pressed && !joystickWasPressed) {
      handleJoystickClick();
    }
    joystickWasPressed = pressed;
  }

  updateClock(now);

  if (background == 4 && now - lastDistanceRead >= distanceInterval) {
    lastDistanceRead = now;
    measureDistance();
    updateDistanceNumber();
  }

  updateBuzzer(now);

  if (background == 3) {
    updateSnake(now);
  }
}
