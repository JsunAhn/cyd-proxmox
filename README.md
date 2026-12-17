# CYD Proxmox Monitor

ESP32 CYD에서 Proxmox 리소스와 가상 머신, 컨테이너 상태를 확인하는 읽기 전용 모니터입니다.
CPU/RAM/업타임, QEMU/LXC 목록과 1시간 네트워크 그래프를 표시합니다.
Wi-Fi와 Proxmox 접속 정보는 SD카드에서 읽으며, 모니터링에는 Proxmox 표준 API만 사용합니다.

## 실제 구동 사진

![ESP32-2432S028R에서 실행 중인 CYD Proxmox Monitor](docs/images/cyd-proxmox-monitor.png)

ESP32-2432S028R 실물에서 Proxmox 지표와 QEMU/LXC 목록을 표시한 모습입니다.
사진에는 촬영 환경의 VM 및 컨테이너 이름이 포함되어 있습니다.

## 대상 보드 / 빌드

대상 보드는 **ESP32-2432S028R, ESP-WROOM-32, 2.8인치 ILI9341,
저항막 터치, 기본 해상도 240×320** CYD입니다.
기본 빌드 설정은 이 모델용이며 화면은 가로 방향 **320×240**으로 표시합니다.
ST7789, ESP32-S3, 다른 CYD 변형에는 그대로 사용하지 마세요.
SD는 VSPI(CS=5/SCK=18/MISO=19/MOSI=23), TFT는 HSPI를 사용합니다.
핀 출처: https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md
SD API: https://github.com/espressif/arduino-esp32/tree/master/libraries/SD

PlatformIO를 설치한 후 프로젝트 루트에서:

```sh
pio run
pio run --target upload
pio device monitor
```

의존성은 `platformio.ini`에 버전을 고정했습니다. 장치를 연결한 뒤 포트를 선택하세요.
Arduino IDE를 사용할 경우 `proxmox_mon/proxmox_mon.ino`를 열고 ESP32 보드 패키지(보드: **ESP32 Dev Module**),
ArduinoJson 6.21.5, TFT_eSPI 2.5.43을 설치하세요. **TFT_eSPI 라이브러리 설정에도**
`platformio.ini`의 디스플레이 핀/드라이버/USE_HSPI_PORT 설정을 적용해야 합니다.
헤더에서만 TFT 설정을 바꾸면 라이브러리 전체에 적용되지 않습니다.

터치 기능은 사용하지 않습니다. 빌드 시 TOUCH_CS 미정의 경고는 이 구성에서 예상됩니다.

## SD카드 설정

1. SD카드를 FAT32로 포맷합니다.
2. `sd/config.example.json`을 SD 루트의 `config.json`으로 복사합니다(UTF-8, BOM 없음).
3. Wi-Fi, Proxmox 주소, 노드명, API 토큰을 자신의 값으로 바꿉니다.
4. 기본 TLS 검증을 위해 자신의 Proxmox CA 인증서를 SD 루트에 `proxmox-ca.pem`으로 저장합니다.
5. 전원을 끈 상태에서 SD를 넣고 부팅합니다. 설정 변경 후에는 RESET을 누릅니다.

`base_url`은 `https://호스트:8006` 형식의 서버 주소만 입력합니다.
`/api2/json`은 펌웨어가 붙입니다. `node`는 Proxmox 노드의 실제 이름입니다.
`token_id`는 `사용자@realm!토큰이름`, `token_secret`은 발급 시 표시되는 비밀 값입니다.
Wi-Fi 비밀번호가 없는 네트워크는 빈 문자열을 사용합니다. 갱신은 2~3600초(기본 5초)입니다.

## TLS / 권한

기본값 `tls.insecure=false`는 CA와 서버 호스트명을 검증합니다.
서버 인증서의 이름과 일치하는 DNS 이름을 사용하세요. 인증서 유효기간 확인을 위해
Wi-Fi 연결 후 NTP 시간 동기화를 기다립니다. NTP 접근이 불가능하면 API 요청을 보류합니다.
부득이한 로컬 테스트에만 `tls.insecure=true`를 사용할 수 있습니다. 이 경우 CA가 필요 없지만
서버 신원 검증이 없어져 토큰을 가로챌 위험이 있습니다. 공개 예제 기본값은 검증을 유지합니다.

Proxmox에 모니터링 전용 사용자와 API 토큰을 생성하고 필요한 경로에 읽기 전용 권한을
부여하세요. 예: 관련 노드/VM을 조회할 수 있는 PVEAuditor 역할. 토큰 권한 분리를 켰다면
사용자와 토큰 양쪽의 권한을 확인하세요. 관리자 계정 토큰을 사용하지 마세요.
SD 설정은 평문입니다. 카드를 소유한 사람은 비밀번호와 토큰을 읽을 수 있습니다.

## 동작 / 한계

- 상태 `/nodes/{node}/status`, VM `/qemu`, 컨테이너 `/lxc`, RRD `/rrddata`만 GET 요청합니다.
- VM/LXC는 각각 최대 20개 수집합니다. 화면에 스크롤이 없어 많은 항목은 화면 아래로 잘립니다.
- 네트워크 그래프는 원본의 고정 축/60개 샘플 방식을 유지합니다.
- SD 누락/JSON 오류/필수 값 누락은 화면에 안내합니다. 수정 후 RESET하세요.
- Wi-Fi 연결은 20초 제한으로 재시도합니다. API 응답 본문과 토큰은 로그에 출력하지 않습니다.
- API 장애 시 이전 수치가 남을 수 있습니다. 현재 버전에는 데이터 STALE 표시가 없습니다.
- 실제 보드에서 SD/TFT 동시 동작과 서버 연결을 확인한 뒤 배포용 바이너리를 만드세요.

## 확인 결과

2026-12-01: `pio run` 성공. RAM 정적 사용량 50,880 bytes, 플래시 999,485 bytes.
2026-12-17: 실물 구동 사진에서 화면 및 Proxmox 지표/QEMU·LXC 목록 표시를 확인했습니다.
장시간 동작, 재접속 및 CA 인증서 검증 모드는 추가 확인이 필요합니다.

## 라이선스

이 프로젝트의 코드와 문서는 [MIT License](LICENSE)로 공개합니다.
Copyright (c) 2026 Jusun Lab.
의존 라이브러리에는 각 라이브러리의 라이선스가 별도로 적용됩니다.
