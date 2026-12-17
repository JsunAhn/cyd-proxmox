# CYD Proxmox Monitor

Proxmox 관리 화면을 매번 열지 않아도 서버 상태를 한눈에 볼 수 있도록, 2.8인치 CYD로 모니터를 만들었습니다.

**[브라우저에서 바로 설치하기](https://jusun.org/esp/cyd-proxmox)** · PC용 Chrome이나 Edge에서 펌웨어를 설치하거나 BIN 파일을 내려받을 수 있습니다.

![CYD 화면에 표시된 서버 사용량, 네트워크 그래프와 QEMU·LXC 목록](docs/images/cyd-proxmox-monitor.png)

화면 위쪽에는 CPU와 메모리 사용량, 서버 가동 시간, 최근 한 시간 동안의 네트워크 트래픽이 나옵니다. 아래쪽에는 가상 머신(QEMU)과 컨테이너(LXC)를 나란히 배치했습니다. 이름 옆의 초록색 점은 실행 중이라는 뜻이고, 빨간색 점은 그 외의 상태를 나타냅니다.

CYD가 Wi-Fi로 Proxmox VE API에 직접 접속하므로 서버에 별도 프로그램을 설치할 필요가 없습니다. Wi-Fi나 서버 주소가 바뀌면 **SD카드의 `config.json`만 수정하고 보드를 재시작**하면 됩니다.

## 준비물

- **ESP32-2432S028R** 보드(Cheap Yellow Display, 줄여서 CYD)
- FAT32로 포맷한 microSD 카드
- Proxmox에서 모니터링할 노드와 가상 머신, 컨테이너를 조회할 수 있는 API 토큰
- 서버 인증서 검증에 사용할 CA 인증서(PEM 형식)

사진 속 보드는 ESP-WROOM-32와 ILI9341을 사용합니다. 240×320 화면을 가로로 돌려 쓰며 터치 기능은 사용하지 않습니다. ST7789 패널이나 ESP32-S3를 쓴 제품은 드라이버와 핀 배치가 다를 수 있습니다.

## 1. SD카드에 접속 정보 넣기

[설정 예제](sd/config.example.json)를 SD카드의 최상위 폴더에 복사하고 파일 이름을 `config.json`으로 바꿉니다. 아래 표를 참고해 예시 값을 바꾼 뒤 UTF-8(BOM 없음)로 저장하세요.

| 항목 | 입력할 값 |
| --- | --- |
| `wifi.ssid` | 연결할 Wi-Fi 이름 |
| `wifi.password` | Wi-Fi 비밀번호. 비밀번호가 없으면 `""` |
| `proxmox.base_url` | `https://pve.example.com:8006`처럼 주소와 포트까지만 입력합니다. `/api2/json`은 자동으로 붙습니다. |
| `proxmox.node` | Proxmox 관리 화면 왼쪽에 표시되는 노드 이름(예시 `pve`) |
| `proxmox.token_id` | 사용자 이름과 인증 영역, 토큰 이름을 합친 값(예시 `monitor@pve!cyd`) |
| `proxmox.token_secret` | 토큰을 만들 때 표시된 비밀 값 |
| `refresh_seconds` | 상태를 갱신할 간격입니다. 기본값은 5초이며 2초부터 3,600초까지 설정할 수 있습니다. |

토큰은 모니터링 전용 계정으로 만들고 필요한 범위에만 읽기 권한을 주세요. Proxmox의 `PVEAuditor` 역할을 사용할 수 있습니다. 토큰 권한을 분리했다면 계정과 토큰 양쪽에 조회 권한이 있어야 합니다.

SD카드에는 비밀번호와 토큰이 평문으로 저장됩니다. 실제 접속 정보를 넣은 `config.json`은 공유하지 마세요.

### 인증서 준비하기

기본 설정(`tls.insecure`가 `false`)에서는 CYD가 접속할 서버의 인증서를 확인합니다. 서버 인증서를 발급한 CA의 인증서를 `proxmox-ca.pem`으로 저장해 `config.json` 옆에 넣으세요. `base_url`에는 서버 인증서에 적힌 호스트 이름을 사용합니다.

```text
SD카드
├── config.json
└── proxmox-ca.pem
```

## 2. 보드에 펌웨어 올리기

### 웹에서 바로 설치하기

펌웨어를 직접 빌드할 필요 없이 USB로 설치할 수 있습니다.

1. 전원을 끈 CYD에 준비한 SD카드를 넣고 데이터 전송이 가능한 USB 케이블로 PC에 연결합니다.
2. PC용 Chrome이나 Edge에서 [CYD-PROXMOX 웹 설치 도구](https://jusun.org/esp/cyd-proxmox)를 열고 **USB로 설치하기**를 누릅니다.
3. CYD가 연결된 시리얼 포트를 선택하고 화면 안내에 따라 설치합니다. 기존 펌웨어를 덮어쓰므로 설치가 끝날 때까지 케이블을 뽑지 마세요.

설치가 끝나면 아래 3단계에서 서버 상태를 확인하세요. 소스 코드를 수정해 직접 빌드하려면 Arduino IDE나 PlatformIO를 사용하세요.

### Arduino IDE

1. ESP32 보드 패키지와 ArduinoJson 6.21.5, TFT_eSPI 2.5.43을 설치합니다.
2. TFT_eSPI 라이브러리의 설정 파일에 [platformio.ini](platformio.ini)에 적힌 ILI9341 드라이버와 화면 핀 설정을 적용하고 `USE_HSPI_PORT`를 켭니다. Arduino IDE는 `platformio.ini`를 읽지 않으므로 TFT_eSPI를 따로 설정해야 합니다.
3. [proxmox_mon.ino](proxmox_mon/proxmox_mon.ino)를 열고 **도구 → 보드 → esp32 → ESP32 Dev Module**을 선택합니다.
4. 보드를 USB로 연결하고 **도구 → 포트**에서 해당 포트를 선택한 뒤 업로드합니다.

### PlatformIO

보드를 USB로 연결한 뒤 `platformio.ini`가 있는 폴더에서 아래 명령을 차례로 실행합니다.

```sh
pio run
pio run --target upload
pio device monitor
```

화면은 HSPI, SD카드는 VSPI를 사용합니다. SD카드 핀은 CS 5, SCK 18, MISO 19, MOSI 23입니다. 자세한 내용은 [CYD 핀 배치](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md)와 [ESP32 SD 라이브러리 문서](https://github.com/espressif/arduino-esp32/tree/master/libraries/SD)를 참고하세요.

## 3. 전원을 켜고 화면 확인하기

SD카드를 이미 넣었다면 RESET 버튼을 누르세요. 아직 넣지 않았다면 전원을 끄고 카드를 넣은 뒤 다시 켜세요. Wi-Fi에 연결되면 서버 상태와 목록을 불러옵니다. 네트워크 그래프는 1분마다 갱신됩니다.

### 업로드나 연결이 잘 안될 때

- **`Missing / invalid proxmox-ca.pem`** — SD카드 최상위에 인증서 파일이 있는지, 파일 이름과 PEM 형식이 맞는지 확인하세요. 로컬에서 연결만 시험할 때는 설정 파일의 `"insecure": false`를 `"insecure": true`로 바꾸면 인증서 없이 접속할 수 있습니다. 이때는 서버 신원을 확인하지 않아 토큰이 노출될 수 있습니다.
- **`Wrong --chip argument?`** — Arduino IDE에서 보드를 **ESP32 Dev Module**로 선택했는지 확인하세요. 사진 속 모델은 일반 ESP32입니다.
- **`Waiting for NTP time`** — 인증서의 유효기간을 확인하려면 현재 시각이 필요합니다. 시리얼 모니터에 이 메시지가 계속 나오면 네트워크에서 NTP 서버에 접속할 수 있는지 확인하세요.
- **서버 수치가 그대로일 때** — Wi-Fi 연결이 끊기면 자동으로 재접속을 시도합니다. 한 번에 최대 20초까지 기다립니다. Proxmox API가 응답하지 않으면 별도 경고 없이 마지막으로 받은 값이 화면에 남을 수 있습니다.

SD카드의 설정이나 인증서를 수정한 뒤에는 카드를 다시 넣고 RESET 버튼을 누르세요.

## 현재 버전에서 알아둘 점

- 가상 머신과 컨테이너는 각각 최대 20개까지 불러옵니다. 화면을 스크롤할 수 없어 목록이 길면 아래쪽 항목은 보이지 않습니다.
- 네트워크 그래프는 최근 한 시간의 데이터를 최대 60개까지 표시합니다. 세로축 범위는 고정돼 있습니다.
- ESP32-2432S028R에서 서버 사용량과 QEMU·LXC 목록이 표시되는 것을 확인했습니다. 장시간 사용과 Wi-Fi 재연결, CA 인증서를 사용한 접속은 아직 충분히 시험하지 못했습니다.

## 라이선스

Copyright (c) 2026 Jusun Lab.

코드와 문서는 [MIT 라이선스](LICENSE)로 배포합니다. 각 라이브러리에는 해당 라이브러리의 라이선스가 적용됩니다.
