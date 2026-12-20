
#include <Arduino.h>
#include <Wire.h>
#include <memory>
#include <math.h>
#include <string.h>

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "Arduino_GFX_Library.h"
#include "Arduino_DriveBus_Library.h"
#include "sensor/imu/qmi8658/SensorQMI8658.hpp"
// Waveshare ESP32-S3-Touch-LCD-1.69 예제의 board_config/pin_config.h를 이 폴더에 복사해 두세요.
#include "pin_config.h"
#include "HWCDC.h"

HWCDC USBSerial;

// =====================================
// Wi-Fi 설정
// =====================================
// Wi-Fi 이름과 비밀번호는 secrets.h에 따로 두고 Git에 올리지 않아요.
// secrets.example.h를 secrets.h로 복사한 뒤 값을 채워 주세요.
#include "secrets.h"

// =====================================
// LCD 설정
// =====================================
Arduino_DataBus *bus = new Arduino_ESP32SPI(
  LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI
);

Arduino_GFX *gfx = new Arduino_ST7789(
  bus, LCD_RST,
  0, true,
  LCD_WIDTH, LCD_HEIGHT,
  0, 20, 0, 20
);

// =====================================
// 캐릭터 색상
// =====================================
#define PET_BG       RGB565_BLACK
#define PET_EYE      RGB565_WHITE
#define PET_CHEEK    RGB565_MAGENTA
#define PET_MOUTH    RGB565_WHITE

int centerX;
int centerY;

// =====================================
// 날씨 데이터
// =====================================
float temperature = 0.0;
int weatherCode = -1;
bool weatherAvailable = false;

// =====================================
// 화면 상태
// =====================================
bool showingWeather = false;
bool touchActive = false;
bool autoBlinking = false;

// =====================================
// 흔들기 감지 / 어지러운 상태
// =====================================
SensorQMI8658 qmi;
AccelerometerData accel;
GyroscopeData gyro;

bool imuReady = false;
bool isDizzy = false;
bool weatherBeforeDizzy = false;
bool hasPreviousAccel = false;

float previousAx = 0.0f;
float previousAy = 0.0f;
float previousAz = 0.0f;

unsigned long dizzyUntil = 0;
unsigned long lastShakeTime = 0;

const unsigned long DIZZY_DURATION = 2500;
const unsigned long SHAKE_COOLDOWN = 3000;

int touchStartX = 0;
int lastTouchX = 0;

unsigned long nextBlink = 0;
unsigned long blinkUntil = 0;
unsigned long nextWeatherFetch = 0;

const unsigned long WEATHER_REFRESH_TIME = 600000;

// =====================================
// 터치 센서
// =====================================
static constexpr uint32_t TOUCH_I2C_SPEED = 400000;

std::shared_ptr<Arduino_IIC_DriveBus> IIC_Bus =
  std::make_shared<Arduino_HWIIC>(
    IIC_SDA, IIC_SCL, &Wire
  );

void Arduino_IIC_Touch_Interrupt(void);

std::unique_ptr<Arduino_IIC> CST816T(
  new Arduino_CST816x(
    IIC_Bus,
    CST816T_DEVICE_ADDRESS,
    TP_RST,
    TP_INT,
    Arduino_IIC_Touch_Interrupt
  )
);

volatile bool touchInterrupt = false;

void Arduino_IIC_Touch_Interrupt(void) {
  touchInterrupt = true;
}

// =====================================
// 캐릭터 얼굴
// =====================================
void drawPet(bool blink) {
  gfx->fillScreen(PET_BG);

  int eyeY = centerY - 24;
  int leftEyeX = centerX - 39;
  int rightEyeX = centerX + 27;

  if (blink) {
    gfx->fillRoundRect(
      leftEyeX, eyeY + 10, 20, 5, 2, PET_EYE
    );

    gfx->fillRoundRect(
      rightEyeX, eyeY + 10, 20, 5, 2, PET_EYE
    );
  } else {
    gfx->fillRoundRect(
      leftEyeX, eyeY, 20, 32, 9, PET_EYE
    );

    gfx->fillRoundRect(
      rightEyeX, eyeY, 20, 32, 9, PET_EYE
    );

    gfx->fillCircle(
      leftEyeX + 8, eyeY + 9, 5, PET_BG
    );

    gfx->fillCircle(
      rightEyeX + 8, eyeY + 9, 5, PET_BG
    );
  }

  gfx->fillCircle(
    centerX - 65, centerY + 20, 9, PET_CHEEK
  );

  gfx->fillCircle(
    centerX + 65, centerY + 20, 9, PET_CHEEK
  );

  gfx->drawLine(
    centerX - 13, centerY + 25,
    centerX - 7, centerY + 32, PET_MOUTH
  );

  gfx->drawLine(
    centerX - 7, centerY + 32,
    centerX, centerY + 35, PET_MOUTH
  );

  gfx->drawLine(
    centerX, centerY + 35,
    centerX + 7, centerY + 32, PET_MOUTH
  );

  gfx->drawLine(
    centerX + 7, centerY + 32,
    centerX + 13, centerY + 25, PET_MOUTH
  );
}

// =====================================
// 어지러운 표정
// =====================================
void drawDizzyPet() {
  gfx->fillScreen(PET_BG);

  int eyeY = centerY - 20;
  int leftEyeX = centerX - 39;
  int rightEyeX = centerX + 27;

  // 왼쪽 X자 눈
  gfx->drawLine(
    leftEyeX, eyeY,
    leftEyeX + 20, eyeY + 25, PET_EYE
  );
  gfx->drawLine(
    leftEyeX + 20, eyeY,
    leftEyeX, eyeY + 25, PET_EYE
  );

  // 오른쪽 X자 눈
  gfx->drawLine(
    rightEyeX, eyeY,
    rightEyeX + 20, eyeY + 25, PET_EYE
  );
  gfx->drawLine(
    rightEyeX + 20, eyeY,
    rightEyeX, eyeY + 25, PET_EYE
  );

  // 볼
  gfx->fillCircle(
    centerX - 65, centerY + 20, 9, PET_CHEEK
  );
  gfx->fillCircle(
    centerX + 65, centerY + 20, 9, PET_CHEEK
  );

  // 어지러운 입
  gfx->drawLine(
    centerX - 12, centerY + 30,
    centerX - 5, centerY + 25, PET_MOUTH
  );
  gfx->drawLine(
    centerX - 5, centerY + 25,
    centerX + 3, centerY + 33, PET_MOUTH
  );
  gfx->drawLine(
    centerX + 3, centerY + 33,
    centerX + 12, centerY + 27, PET_MOUTH
  );
}

// =====================================
// 터치 센서 초기화
// =====================================
void initializeTouch() {
  while (!CST816T->begin(TOUCH_I2C_SPEED)) {
    USBSerial.println("Touch initialization failed!");
    delay(1000);
  }

  CST816T->IIC_Write_Device_State(
    CST816T->Arduino_IIC_Touch::Device::TOUCH_DEVICE_INTERRUPT_MODE,
    CST816T->Arduino_IIC_Touch::Device_Mode::TOUCH_DEVICE_INTERRUPT_PERIODIC
  );

  touchInterrupt = false;

  USBSerial.println("Touch sensor ready!");
}

// =====================================
// QMI8658C 센서 초기화
// =====================================
void initializeIMU() {
  USBSerial.println("Initializing QMI8658C...");

  // CST816T 터치 센서와 같은 I2C 버스(Wire)를 공유한다.
  // QMI8658C 기본 주소는 0x6B, 보드 I2C 핀은 SDA=11 / SCL=10.
  // Wire는 CST816T 터치 센서 초기화 과정에서 이미 시작했으므로
  // 여기서는 기존 I2C 버스를 그대로 공유하고 핀 재초기화를 하지 않는다.
  if (!qmi.begin(Wire, 0x6B)) {
    USBSerial.println("QMI8658 initialization failed!");
    USBSerial.println("Shake detection is disabled.");
    imuReady = false;
    return;
  }

  // 신형 SensorLib v0.5.2 API: 가속도 ±4g / 125Hz
  bool accelConfigured = qmi.configAccel(
    AccelFullScaleRange::FS_4G,
    125.0f
  );

  // 자이로 ±500 dps / 약 112Hz
  bool gyroConfigured = qmi.configGyro(
    GyroFullScaleRange::FS_500_DPS,
    112.0f
  );

  if (!accelConfigured || !gyroConfigured) {
    USBSerial.println("QMI8658 configuration failed!");
    imuReady = false;
    return;
  }

  if (!qmi.enableAccel() || !qmi.enableGyro()) {
    USBSerial.println("QMI8658 enable failed!");
    imuReady = false;
    return;
  }

  imuReady = true;
  hasPreviousAccel = false;

  USBSerial.println("QMI8658 sensor ready!");
}

// =====================================
// 흔들기 감지 및 어지러운 표정 처리
// =====================================
void updateShake() {
  unsigned long now = millis();

  // 어지러운 상태의 종료는 센서 데이터 수신 여부와 관계없이 처리한다.
  if (isDizzy && now >= dizzyUntil) {
    isDizzy = false;
    showingWeather = weatherBeforeDizzy;

    if (showingWeather) {
      drawWeatherScreen();
    } else {
      drawPet(false);
      nextBlink = now + 3000;
    }

    autoBlinking = false;
    USBSerial.println("Pet recovered!");
    return;
  }

  if (!imuReady || !qmi.isDataReady()) {
    return;
  }

  bool accelOK = qmi.readAccel(accel);
  bool gyroOK = qmi.readGyro(gyro);

  if (!accelOK || !gyroOK) {
    return;
  }

  // 가속도는 m/s² 단위이므로 연속 샘플 간 변화량을 계산한다.
  float accelerationChange = 0.0f;

  if (hasPreviousAccel) {
    float dx = accel.mps2.x - previousAx;
    float dy = accel.mps2.y - previousAy;
    float dz = accel.mps2.z - previousAz;

    accelerationChange = sqrtf(
      dx * dx + dy * dy + dz * dz
    );
  }

  previousAx = accel.mps2.x;
  previousAy = accel.mps2.y;
  previousAz = accel.mps2.z;
  hasPreviousAccel = true;

  // 자이로 값은 degrees/second 단위다.
  float gyroMagnitude = sqrtf(
    gyro.dps.x * gyro.dps.x +
    gyro.dps.y * gyro.dps.y +
    gyro.dps.z * gyro.dps.z
  );

  // 흔들기 임계값: 회전 속도 또는 가속도 변화량
  // 0.85g에 해당하는 약 8.3m/s²를 기준으로 사용한다.
  bool shaken =
    (gyroMagnitude > 220.0f) ||
    (accelerationChange > 8.3f);

  // 이미 어지럽거나, 터치 중이거나, 쿨다운 중이면 새 흔들기 무시
  if (
    shaken &&
    !isDizzy &&
    !touchActive &&
    now - lastShakeTime >= SHAKE_COOLDOWN
  ) {
    isDizzy = true;
    weatherBeforeDizzy = showingWeather;
    showingWeather = false;

    dizzyUntil = now + DIZZY_DURATION;
    lastShakeTime = now;

    autoBlinking = false;
    drawDizzyPet();

    USBSerial.println("Pet is dizzy!");
  }
}

// =====================================
// Wi-Fi 연결
// =====================================
void connectWiFi() {
  USBSerial.println("Connecting to Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    USBSerial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    USBSerial.println("\nWi-Fi connected!");
    USBSerial.println(WiFi.localIP());
  } else {
    USBSerial.println("\nWi-Fi connection failed!");
  }
}

// =====================================
// 서울 날씨 가져오기
// =====================================
void getSeoulWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    USBSerial.println("Wi-Fi is not connected!");
    return;
  }

  USBSerial.println("Getting Seoul weather...");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  String url =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=37.5665"
    "&longitude=126.9780"
    "&current=temperature_2m,weather_code"
    "&timezone=Asia%2FSeoul";

  http.setTimeout(15000);

  if (!http.begin(client, url)) {
    USBSerial.println("HTTP initialization failed!");
    return;
  }

  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    String response = http.getString();

    JsonDocument doc;

    DeserializationError error =
      deserializeJson(doc, response);

    if (error) {
      USBSerial.print("JSON parsing failed: ");
      USBSerial.println(error.c_str());
      weatherAvailable = false;
    }
    else if (
      doc["current"]["temperature_2m"].is<float>() &&
      doc["current"]["weather_code"].is<int>()
    ) {
      temperature = doc["current"]["temperature_2m"];
      weatherCode = doc["current"]["weather_code"];

      weatherAvailable = true;

      USBSerial.println("===== SEOUL WEATHER =====");
      USBSerial.printf("Temperature: %.1f C\n", temperature);
      USBSerial.printf("Weather code: %d\n", weatherCode);
      USBSerial.println("=========================");
    }
    else {
      USBSerial.println("Weather data is missing!");
      weatherAvailable = false;
    }
  }
  else {
    USBSerial.printf("HTTP error: %d\n", httpCode);
  }

  http.end();
}

// =====================================
// 날씨 상태 텍스트
// =====================================
const char* getWeatherText(int code) {
  if (code == 0) return "CLEAR";
  if (code <= 3) return "CLOUDY";
  if (code == 45 || code == 48) return "FOGGY";

  if (code >= 51 && code <= 67) return "RAIN";
  if (code >= 71 && code <= 77) return "SNOW";
  if (code >= 80 && code <= 82) return "RAIN";
  if (code == 85 || code == 86) return "SNOW";
  if (code >= 95) return "STORM";

  return "UNKNOWN";
}

// =====================================
// 구름 그리기
// =====================================
void drawCloud(int x, int y, uint16_t color) {
  gfx->fillCircle(x - 20, y, 19, color);
  gfx->fillCircle(x, y - 13, 23, color);
  gfx->fillCircle(x + 22, y, 18, color);

  gfx->fillRoundRect(
    x - 37, y - 2, 76, 23, 10, color
  );
}

// =====================================
// 날씨 아이콘
// =====================================
void drawWeatherIcon(int code) {
  uint16_t white = gfx->color565(240, 245, 255);
  uint16_t blue = gfx->color565(70, 170, 255);
  uint16_t yellow = gfx->color565(255, 210, 70);
  uint16_t gray = gfx->color565(140, 155, 175);

  if (code == 0) {
    // 맑음: 태양
    gfx->fillCircle(120, 130, 27, yellow);

    for (int angle = 0; angle < 360; angle += 45) {
      float rad = angle * 3.14159 / 180.0;

      int x1 = 120 + cos(rad) * 37;
      int y1 = 130 + sin(rad) * 37;
      int x2 = 120 + cos(rad) * 49;
      int y2 = 130 + sin(rad) * 49;

      gfx->drawLine(x1, y1, x2, y2, yellow);
    }
  }
  else if (code >= 1 && code <= 3) {
    // 구름
    if (code == 1) {
      gfx->fillCircle(95, 110, 22, yellow);
    }

    drawCloud(120, 135, white);
  }
  else if (code == 45 || code == 48) {
    // 안개
    for (int i = 0; i < 4; i++) {
      gfx->drawRoundRect(
        60, 95 + i * 18, 120, 7, 3, gray
      );
    }
  }
  else if (
    (code >= 71 && code <= 77) ||
    code == 85 || code == 86
  ) {
    // 눈
    drawCloud(120, 120, white);

    for (int i = 0; i < 3; i++) {
      int x = 90 + i * 30;

      gfx->drawLine(
        x - 5, 170, x + 5, 180, blue
      );

      gfx->drawLine(
        x + 5, 170, x - 5, 180, blue
      );
    }
  }
  else {
    // 비 또는 폭풍
    drawCloud(120, 120, white);

    for (int i = 0; i < 3; i++) {
      int x = 90 + i * 30;

      gfx->drawLine(
        x, 155, x - 8, 173, blue
      );
    }

    if (code >= 95) {
      gfx->drawLine(130, 150, 115, 170, yellow);
      gfx->drawLine(115, 170, 127, 170, yellow);
      gfx->drawLine(127, 170, 115, 188, yellow);
    }
  }
}

// =====================================
// 날씨 화면
// =====================================
void drawWeatherScreen() {
  gfx->fillScreen(PET_BG);

  uint16_t white = gfx->color565(240, 245, 255);
  uint16_t cyan = gfx->color565(90, 210, 255);

  // 상단 제목
  gfx->setTextColor(cyan);
  gfx->setTextSize(2);
  gfx->setCursor(90, 20);
  gfx->print("SEOUL");

  // 구분선
  gfx->drawFastHLine(35, 48, 170, cyan);

  if (!weatherAvailable) {
    gfx->setTextColor(white);
    gfx->setTextSize(2);
    gfx->setCursor(78, 125);
    gfx->print("NO DATA");

    gfx->setCursor(60, 165);
    gfx->print("CHECK WIFI");
    return;
  }

  // 날씨 아이콘
  drawWeatherIcon(weatherCode);

  // 온도
  char tempText[20];
  snprintf(tempText, sizeof(tempText), "%.1f C", temperature);

  gfx->setTextColor(white);
  gfx->setTextSize(3);
  gfx->setCursor(
    (240 - strlen(tempText) * 18) / 2,
    195
  );
  gfx->print(tempText);

  // 날씨명
  const char* weatherText = getWeatherText(weatherCode);

  gfx->setTextColor(cyan);
  gfx->setTextSize(2);
  gfx->setCursor(
    (240 - strlen(weatherText) * 12) / 2,
    238
  );
  gfx->print(weatherText);
}

// =====================================
// 스와이프 및 터치 처리
// =====================================
void handleTouch() {
  if (!touchInterrupt) {
    return;
  }

  touchInterrupt = false;

  int32_t fingers = CST816T->IIC_Read_Device_Value(
    CST816T->Arduino_IIC_Touch::Value_Information::TOUCH_FINGER_NUMBER
  );

  if (fingers > 0) {
    int32_t x = CST816T->IIC_Read_Device_Value(
      CST816T->Arduino_IIC_Touch::Value_Information::TOUCH_COORDINATE_X
    );

    if (!touchActive) {
      touchActive = true;

      touchStartX = x;
      lastTouchX = x;

      // 펫 화면에서 터치하면 눈 감기
      if (!showingWeather) {
        autoBlinking = false;
        drawPet(true);
      }
    }
    else {
      lastTouchX = x;
    }
  }
  else if (touchActive) {
    touchActive = false;

    int swipeDistance = lastTouchX - touchStartX;

    // 오른쪽 스와이프 → 날씨 화면
    if (swipeDistance >= 45) {
      showingWeather = false;
      autoBlinking = false;

      drawPet(false);
      nextBlink = millis() + 3000;

      USBSerial.println("Pet screen opened!");
    }
    // 왼쪽 스와이프 → 펫 화면
    else if (swipeDistance <= -45) {
      showingWeather = true;
      autoBlinking = false;

      drawWeatherScreen();

      USBSerial.println("Weather screen opened!");
    }
    // 짧은 터치 → 눈 뜨기
    else if (!showingWeather) {
      drawPet(false);
      nextBlink = millis() + 3000;
    }
  }
}

// =====================================
// 초기 설정
// =====================================
void setup() {
  USBSerial.begin(115200);

  if (!gfx->begin()) {
    USBSerial.println("LCD initialization failed!");

    while (true) {
      delay(1000);
    }
  }

  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);

  centerX = gfx->width() / 2;
  centerY = gfx->height() / 2;

  initializeTouch();
  initializeIMU();

  drawPet(false);

  nextBlink = millis() + 3000;

  USBSerial.println("My First AI Pet is ready!");

  // Wi-Fi 연결
  connectWiFi();

  // 최초 날씨 가져오기
  getSeoulWeather();

  nextWeatherFetch = millis() + WEATHER_REFRESH_TIME;
}

// =====================================
// 메인 루프
// =====================================
void loop() {
  unsigned long now = millis();

  // 1. 흔들기 감지
  updateShake();

  // 2. 어지러운 동안에는 터치로 화면이 덮이지 않도록 대기
  if (!isDizzy) {
    handleTouch();
  }

  // 2. 날씨 데이터 10분마다 갱신
  if (now >= nextWeatherFetch) {
    getSeoulWeather();

    nextWeatherFetch = millis() + WEATHER_REFRESH_TIME;

    // 날씨 화면을 보고 있다면 갱신된 데이터 다시 표시
    if (showingWeather && !isDizzy) {
      drawWeatherScreen();
    }
  }

  // 3. 펫 화면에서만 자동 눈 깜빡임
  if (!isDizzy && !showingWeather && !touchActive) {

    if (autoBlinking && now >= blinkUntil) {
      autoBlinking = false;
      drawPet(false);
    }

    if (!autoBlinking && now >= nextBlink) {
      autoBlinking = true;

      blinkUntil = now + 180;
      nextBlink = now + 3500;

      drawPet(true);
    }
  }
}
