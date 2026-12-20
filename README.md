<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0F2027,100:2C5364&height=190&section=header&text=ESP32%20Desktop%20Pet&fontSize=46&fontColor=ffffff&desc=%EC%B1%85%EC%83%81%20%EC%9C%84%EC%97%90%EC%84%9C%20%EB%88%88%EC%9D%84%20%EA%B9%9C%EB%B9%A1%EC%9D%B4%EA%B3%A0%20%EB%82%A0%EC%94%A8%C2%B7%EC%9D%8C%EC%95%85%EC%9D%84%20%EB%B3%B4%EC%97%AC%EC%A3%BC%EB%8A%94%20%EC%9E%91%EC%9D%80%20%ED%8E%AB&descSize=17&descAlignY=72" width="100%"/>

**ESP32-S3 터치 LCD 보드 하나로 만든 개인 IoT 프로젝트**

<br/>

<img src="https://img.shields.io/badge/ESP32--S3-E7352C?style=flat-square&logo=espressif&logoColor=white"/>
<img src="https://img.shields.io/badge/Arduino-00878F?style=flat-square&logo=arduino&logoColor=white"/>
<img src="https://img.shields.io/badge/C++-00599C?style=flat-square&logo=cplusplus&logoColor=white"/>
<img src="https://img.shields.io/badge/Wi--Fi%20%C2%B7%20HTTP-4285F4?style=flat-square"/>
<img src="https://img.shields.io/badge/iOS%20Shortcuts-000000?style=flat-square&logo=apple&logoColor=white"/>

</div>

<br/>

## 📌 프로젝트 개요

| 항목 | 내용 |
| :-- | :-- |
| **기간** | 2026.12 (개인 프로젝트) |
| **보드** | Waveshare ESP32-S3-Touch-LCD-1.69 (LCD·터치·6축 IMU 일체형, 별도 배선 없음) |
| **개발 환경** | Arduino IDE, ESP32 Arduino Core (보드 설정: ESP32S3 Dev Module) |
| **만든 방식** | 기능 아이디어와 동작 확인은 직접 하고, 코드는 AI(Claude) 도움을 받아 작성·수정했어요. |

<br/>

## 🖥️ 구현 화면

| 펫 화면 | 날씨 화면 | 음악 화면 |
| :--: | :--: | :--: |
| <img src="docs/images/01-pet-face.jpg" width="260"/> | <img src="docs/images/02-weather.jpg" width="260"/> | <img src="docs/images/03-music.jpg" width="220"/> |
| 3.5초마다 눈을 깜빡이고,<br/>터치하면 눈을 감아요 | 서울 현재 기온과 날씨 아이콘<br/>(10분마다 갱신) | iPhone에서 듣는 곡 정보,<br/>긴 한글 제목은 옆으로 흘러가요 |

<br/>

## ✨ 주요 기능

| 기능 | 설명 |
| :-- | :-- |
| 👀 **살아 있는 표정** | 펫 화면에서 자동으로 눈을 깜빡이고, 화면을 누르고 있으면 눈을 감아요. |
| 👉 **스와이프 화면 전환** | 펫 화면에서 오른쪽으로 밀면 날씨, 왼쪽으로 밀면 음악 화면으로 가고, 반대로 밀면 펫으로 돌아와요. (45px 이상 움직임만 스와이프로 인식) |
| 😵 **흔들면 어지러움** | QMI8658 6축 IMU의 자이로 크기(220 dps 초과) 또는 가속도 변화량(8.3 초과)으로 흔들림을 감지해, 눈이 X자인 '어지러운' 표정을 2.5초 보여 줘요. 연속 감지를 막는 3초 쿨다운이 있어요. |
| 🌦️ **서울 날씨** | Open-Meteo API(HTTPS)에서 서울의 현재 기온과 날씨 코드를 받아 맑음·흐림·안개·비·눈·뇌우 아이콘으로 그려요. 10분마다 갱신해요. |
| 🎵 **지금 듣는 음악** | iPhone 단축어가 Apple Music의 곡 제목·아티스트·앨범을 JSON으로 만들어 ESP32의 `/music`에 HTTP POST로 보내면, 음악 화면에 바로 보여 줘요. |
| 🇰🇷 **한글 표시와 스크롤** | U8g2 한글 폰트로 곡 정보를 그리고, UTF-8 글자 폭을 직접 계산해 화면보다 긴 줄은 마키(marquee)처럼 흘러가게 했어요. |

<br/>

## 🔁 데이터 흐름

```mermaid
flowchart LR
    subgraph Phone["📱 iPhone"]
        AM["Apple Music<br/>현재 노래"] --> SC["단축어<br/>AI Pet Music"]
    end
    subgraph ESP["🟦 ESP32-S3 (Wi-Fi)"]
        WS["WebServer :80<br/>POST /music"]
        HC["HTTPS 클라이언트"]
        IMU["QMI8658 IMU"]
        TP["CST816T 터치"]
        LCD["1.69인치 LCD<br/>펫 · 날씨 · 음악"]
    end
    API["☁️ Open-Meteo API"]

    SC -- "JSON {title, artist, album, playing}" --> WS
    HC -- "10분마다 GET" --> API
    API -- "기온 · 날씨 코드" --> HC
    WS --> LCD
    HC --> LCD
    IMU -- "흔들림 감지" --> LCD
    TP -- "터치 · 스와이프" --> LCD
```

**iPhone 단축어 구성** (내부 IP는 가렸어요)

<img src="docs/images/04-shortcut.png" width="300"/>

1. `현재 노래 가져오기`
2. `사전`으로 `title`, `artist`, `album`, `playing` 만들기
3. `URL 콘텐츠 가져오기`: `http://<ESP32_IP>/music`, 메서드 POST, 본문은 사전(JSON)

ESP32가 Wi-Fi에 연결되면 시리얼 모니터에 `Music URL: http://<IP>/music`을 찍어 주니, 그 주소를 단축어에 넣으면 돼요.

<br/>

## 🛠️ 하드웨어와 라이브러리

| 구분 | 사용한 것 |
| :-- | :-- |
| **보드** | Waveshare ESP32-S3-Touch-LCD-1.69 (ESP32-S3, ST7789 LCD, CST816T 터치, QMI8658 IMU) |
| **화면** | Arduino_GFX_Library, U8g2 (`u8g2_font_unifont_t_korean1`) |
| **터치** | Arduino_DriveBus_Library (CST816T, 인터럽트 방식) |
| **센서** | SensorLib (QMI8658, 가속도 ±4g · 자이로 ±500dps) |
| **네트워크** | WiFi, WiFiClientSecure, HTTPClient, WebServer (ESP32 Arduino Core) |
| **데이터** | ArduinoJson |

<br/>

## ▶️ 실행 방법

1. Arduino IDE에 ESP32 보드 패키지와 위 라이브러리를 설치해요.
2. Waveshare가 제공하는 ESP32-S3-Touch-LCD-1.69 Arduino 예제의 `board_config/pin_config.h`를 `MyFirstPet/` 폴더에 복사해요.
3. `MyFirstPet/secrets.example.h`를 `secrets.h`로 복사하고 Wi-Fi 이름·비밀번호를 넣어요. (`secrets.h`는 `.gitignore`에 있어서 올라가지 않아요.)
4. 보드를 ESP32S3 Dev Module로 고르고 `MyFirstPet.ino`를 업로드해요.

<br/>

## 🗓️ 개발 과정

| 버전 | 내용 |
| :-- | :-- |
| `v0.1-shake` | 펫 화면(깜빡임·터치)과 날씨 화면, **흔들기 감지 → 어지러움 표정** 추가 |
| `v0.2-sensorlib-fix` | SensorLib 0.5.2 환경에 맞춰 정리. IMU가 터치 센서가 이미 연 I2C 버스를 그대로 쓰게 하고, 어지러움 해제를 센서 데이터 수신과 상관없이 처리하도록 순서를 바꿈 |
| `v1.0` | **음악 화면** 추가: `/music` 웹 서버, iPhone 단축어 연동, 한글 폰트와 긴 제목 스크롤, 펫·날씨·음악 3화면 스와이프 |

커밋 기록에서 버전별 코드 변화를 볼 수 있어요.

<br/>

## 🔐 보안 개선 과제

보안 분야를 공부하면서 다시 보니, 동작에 집중하느라 남겨 둔 약점이 있어요. 다음에 고칠 목록이에요.

- [ ] **HTTPS 인증서 검증 끔**: 날씨 요청에 `client.setInsecure()`를 써서 서버 인증서를 확인하지 않아요. 중간자 공격에 취약하므로, Open-Meteo의 루트 CA를 `setCACert()`로 넣어 검증하도록 바꿀 예정이에요.
- [ ] **`/music`에 인증 없음**: 같은 Wi-Fi에 있는 누구나 POST로 화면 내용을 바꿀 수 있어요. 단축어와 ESP32가 공유하는 토큰을 헤더로 확인하거나, 허용할 기기를 제한하려고 해요.
- [ ] **입력 길이 제한**: 받은 JSON 문자열 길이를 제한해 메모리를 과하게 쓰지 않게 할 예정이에요.
- [x] **비밀값 분리**: Wi-Fi 이름·비밀번호를 코드에서 빼서 `secrets.h`로 옮기고 Git에서 제외했어요.
