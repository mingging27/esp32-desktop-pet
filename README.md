<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0F2027,100:2C5364&height=190&section=header&text=ESP32%20Desktop%20Pet&fontSize=46&fontColor=ffffff&desc=%EC%B1%85%EC%83%81%20%EC%9C%84%EC%97%90%EC%84%9C%20%EB%88%88%EC%9D%84%20%EA%B9%9C%EB%B9%A1%EC%9D%B4%EA%B3%A0%20%EB%82%A0%EC%94%A8%C2%B7%EC%9D%8C%EC%95%85%EC%9D%84%20%EB%B3%B4%EC%97%AC%EC%A3%BC%EB%8A%94%20%EC%9E%91%EC%9D%80%20%ED%8E%AB&descSize=17&descAlignY=72" width="100%"/>

**ESP32-S3 터치 LCD 보드 기반 개인 IoT 프로젝트**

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

<br/>

## 🖥️ 구현 화면

| 펫 화면 | 날씨 화면 | 음악 화면 |
| :--: | :--: | :--: |
| <img src="docs/images/01-pet-face.jpg" width="260"/> | <img src="docs/images/02-weather.jpg" width="260"/> | <img src="docs/images/03-music.jpg" width="220"/> |
| 3.5초 간격 눈 깜빡임,<br/>터치 시 눈 감음 | 서울 현재 기온 및 날씨 아이콘<br/>(10분 간격 갱신) | iPhone 재생 곡 정보,<br/>긴 한글 제목 스크롤 |

<br/>

## ✨ 주요 기능

| 기능 | 설명 |
| :-- | :-- |
| 👀 **표정 변화** | 자동 눈 깜빡임, 화면 터치 유지 시 눈 감음 |
| 👉 **스와이프 화면 전환** | 펫 화면 기준 오른쪽은 날씨, 왼쪽은 음악 화면으로 전환 (45px 이상 이동 시 인식) |
| 😵 **흔들기 감지** | QMI8658 6축 IMU의 자이로 크기(220 dps 초과) 또는 가속도 변화량(8.3 초과)으로 흔들림 감지, 어지러운 표정 2.5초 표시, 3초 쿨다운으로 연속 감지 방지 |
| 🌦️ **서울 날씨** | Open-Meteo API(HTTPS)의 현재 기온과 날씨 코드를 10분 간격으로 수신, 맑음·흐림·안개·비·눈·뇌우 아이콘으로 표시 |
| 🎵 **재생 중인 음악** | iPhone 단축어가 Apple Music의 곡 제목·아티스트·앨범을 ESP32의 `/music`에 JSON으로 HTTP POST 전송, 음악 화면에 즉시 표시 |
| 🇰🇷 **한글 표시 및 스크롤** | U8g2 한글 폰트로 곡 정보 표시, UTF-8 글자 폭을 계산하여 긴 문자열은 마키(marquee) 방식으로 스크롤 |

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

**iPhone 단축어 구성** (내부 IP 비식별 처리)

<img src="docs/images/04-shortcut.png" width="300"/>

1. `현재 노래 가져오기`
2. `사전`으로 `title`, `artist`, `album`, `playing` 구성
3. `URL 콘텐츠 가져오기`: `http://<ESP32_IP>/music`, 메서드 POST, 본문은 사전(JSON)

ESP32가 Wi-Fi에 연결되면 시리얼 모니터에 `Music URL: http://<IP>/music`이 출력되며, 해당 주소를 단축어에 입력한다.

<br/>

## 🛠️ 하드웨어 및 라이브러리

| 구분 | 사용 항목 |
| :-- | :-- |
| **보드** | Waveshare ESP32-S3-Touch-LCD-1.69 (ESP32-S3, ST7789 LCD, CST816T 터치, QMI8658 IMU) |
| **화면** | Arduino_GFX_Library, U8g2 (`u8g2_font_unifont_t_korean1`) |
| **터치** | Arduino_DriveBus_Library (CST816T, 인터럽트 방식) |
| **센서** | SensorLib (QMI8658, 가속도 ±4g · 자이로 ±500dps) |
| **네트워크** | WiFi, WiFiClientSecure, HTTPClient, WebServer (ESP32 Arduino Core) |
| **데이터** | ArduinoJson |

<br/>

## ▶️ 실행 방법

1. Arduino IDE에 ESP32 보드 패키지와 위 라이브러리를 설치한다.
2. Waveshare가 제공하는 ESP32-S3-Touch-LCD-1.69 Arduino 예제의 `board_config/pin_config.h`를 `MyFirstPet/` 폴더에 복사한다.
3. `MyFirstPet/secrets.example.h`를 `secrets.h`로 복사하고 Wi-Fi 이름과 비밀번호를 입력한다. (`secrets.h`는 `.gitignore`로 제외)
4. 보드를 ESP32S3 Dev Module로 선택하고 `MyFirstPet.ino`를 업로드한다.

<br/>

## 🗓️ 개발 과정

| 버전 | 내용 |
| :-- | :-- |
| v0.1 흔들기 감지 | 펫 화면(깜빡임·터치), 날씨 화면, **흔들기 감지 → 어지러운 표정** 추가 |
| v0.2 센서 수정 | SensorLib 0.5.2 대응, IMU와 터치 센서의 I2C 버스 공유, 어지러움 해제를 센서 데이터 수신과 독립적으로 처리 |
| v1.0 음악 화면 | **음악 화면** 추가: `/music` 웹 서버, iPhone 단축어 연동, 한글 폰트와 긴 제목 스크롤, 펫·날씨·음악 3화면 스와이프 |

<br/>

## 🔐 보안 개선 과제

구현 이후 보안 관점에서 재검토하여 도출한 개선 항목이다.

- [ ] **HTTPS 인증서 미검증**: 날씨 요청에 `client.setInsecure()`를 사용하여 중간자 공격에 취약하므로, Open-Meteo의 루트 CA를 `setCACert()`로 등록하여 검증해야 한다.
- [ ] **`/music` 인증 부재**: 동일 Wi-Fi의 모든 기기가 POST로 화면 내용을 변경할 수 있으므로, 공유 토큰을 헤더로 검증하거나 허용 기기를 제한해야 한다.
- [ ] **입력 길이 미제한**: 과도한 메모리 사용을 방지하기 위해 수신 JSON 문자열의 길이를 제한해야 한다.
- [x] **비밀값 분리**: Wi-Fi 이름과 비밀번호를 `secrets.h`로 분리하고 Git에서 제외하였다.
