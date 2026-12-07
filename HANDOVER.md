# BESA 램프 보드 인수인계

작성일: 2026-12-04

## 1. 개요

- **BESA 램프**는 RCS(로봇 관제 시스템)가 Wi-Fi로 램프를 켜고 끄는 시스템입니다.
- 램프마다 릴레이 보드가 1개씩 붙어 있습니다.
- 보드 이름은 `besa-lampN`입니다. 폴더와 코드 일부에는 예전 이름인 VESA/vesa가 남아 있지만 같은 시스템입니다.
- 2026-11-25에 예전 보드를 전부 Waveshare 보드로 교체했고, 지금은 **besa-lamp1 ~ 11, 총 11대**가 운영 중입니다.

```
RCS 화면 → RCS 백엔드(:8002) → DB(lamp_configs)
                ↓
         램프 서버(:8000) ──WSS(TLS, 포트 5000)──→ 보드 besa-lampN ──릴레이──→ 램프(220V)
```

## 2. 보드 하드웨어

**Waveshare ESP32-S3-Relay-1CH**

| 항목 | 내용 |
|---|---|
| 칩 | ESP32-S3 (PSRAM 8MB, Flash 16MB) |
| 릴레이 | 1채널, GPIO47 (HIGH = ON) |
| 전원 | **5V 전용**. USB-C 또는 단자대(DC 5V +, GND) |
| USB | USB-C. PC에서 COM 포트로 잡힘 (VID 303A / PID 1001). 버튼 없이 업로드 가능 |
| Wi-Fi | 2.4GHz만 지원 (5GHz 안 됨). 안테나를 꼭 달 것 |

### 배선 (중요)

릴레이는 **스위치 역할만 합니다(무전압 접점)**. 릴레이 단자에서는 전기가 나오지 않습니다.

```
220V L(활선) ──→ 릴레이 COM
릴레이 NO     ──→ 램프 L
220V N       ──────────→ 램프 N
```

- 램프 선은 반드시 **NO**에 연결합니다. NC에 연결하면 반대로 동작합니다.
- **3V3 단자는 출력 단자**입니다. 여기에 5V를 넣으면 안 됩니다.
- 단자를 조일 때 선 피복이 물리지 않게 하고, 조인 뒤 선을 살짝 당겨서 확인합니다.
- 예전 5번 자리에서 접촉 불량 때문에 지지직 소리가 나고 램프가 안 켜진 적이 있습니다. 보드는 정상이었고, 다시 배선해서 해결했습니다.
- ⚠️ 배선 작업은 220V를 끈 상태에서 합니다.

## 3. 보드 목록 (현재 운영 중)

| No | 이름 | IP | MAC | channel | POI |
|---|---|---|---|---|---|
| 1 | besa-lamp1 | 192.168.30.201 | 44:BD:8D:78:02:58 | 1 | 944 |
| 2 | besa-lamp2 | 192.168.30.202 | 44:BD:8D:78:09:C8 | 1 | 945 |
| 3 | besa-lamp3 | 192.168.30.203 | 44:BD:8D:78:11:44 | 1 | 946 |
| 4 | besa-lamp4 | 192.168.30.204 | 44:BD:8D:78:12:0C | 1 | 947 |
| 5 | besa-lamp5 | 192.168.30.205 | 44:BD:8D:78:12:B0 | 1 | 948 |
| 6 | besa-lamp6 | 192.168.30.206 | 44:BD:8D:78:05:BC | 1 | 949 |
| 7 | besa-lamp7 | 192.168.30.207 | 44:BD:8D:78:0B:64 | 1 | 950 |
| 8 | besa-lamp8 | 192.168.30.208 | 44:BD:8D:78:11:E0 | 1 | 951 |
| 9 | besa-lamp9 | 192.168.30.209 | 44:BD:8D:78:07:64 | 1 | 952 |
| 10 | besa-lamp10 | 192.168.30.210 | 44:BD:8D:78:0B:44 | 1 | 953 |
| 11 | besa-lamp11 | 192.168.30.211 | 44:BD:8D:78:11:D4 | 1 | 954 |

- **네트워크:** 사무실 Wi-Fi `s300` (2.4GHz), 공유기 192.168.30.1, 모든 보드 고정 IP
- **IP 규칙:** besa-lampN = 192.168.30.(200+N). 새 보드는 12번(.212)부터 이어서 씁니다.
- **8번 보드(11:E0):** 원래 5번에 있던 보드입니다. 배선 문제로 교체했다가, 보드가 정상인 게 확인돼서 8번으로 다시 쓰고 있습니다.
- **channel은 반드시 1**입니다. 1채널 보드라서 0(CH1+CH2)으로 들어가면 안 됩니다.
- **현장(고객사) 설치 시:** Wi-Fi와 IP 대역이 바뀌므로 모든 보드를 현장 네트워크에서 다시 설정해야 합니다(5-3 참고). DB의 ip_address와 fleet.yaml도 같이 바꿉니다.

## 4. 파일 위치

| 항목 | 위치 |
|---|---|
| 펌웨어 소스 | `Desktop\BESA_LAMP_S3\` (메인: `BESA_LAMP_S3.ino`) |
| 보드 설정값 (이름 접두사, 릴레이 핀) | `BESA_LAMP_S3\BoardConfig.h` |
| 작업 스크립트 | `BESA_LAMP_S3\tools\` (아래 5번 참고) |
| WSS 인증서 | `BESA_LAMP_S3\cert\wss_server.crt` (서버로 복사해서 사용) |
| 인증서 개인키 | `BESA_LAMP_S3\cert\wss_server.key`, `WssCertificate.h`에도 들어 있음. ⚠️ **외부 공유 금지**. 이 git 저장소에 포함되어 있으므로 **저장소는 반드시 비공개로 유지**합니다 |
| 백업 | `BESA_LAMP_S3\backup\` (11/25 초기화 전 DB와 서버 설정, 11/30 절전 해제 전 소스) |
| 램프 서버 | `Desktop\RCS_Basic_VESA_ver-feature-poi-lamp\server\` (`api.py`, `fleet.yaml`, `state.json`, `cert\`) |
| DB | 이 PC의 MariaDB 127.0.0.1:3306, DB `rcs_vesa_db`, 테이블 `lamp_configs` (root / 1234) |

### 펌웨어 빌드 설정

Arduino IDE 기준:

- Board: **ESP32S3 Dev Module**
- USB CDC On Boot: **Enabled**
- Flash Size: **16MB**
- Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)**
- ⚠️ **Erase All Flash Before Sketch Upload: Disabled**
  - 이 옵션을 켜면 이름, IP, Wi-Fi 설정이 지워집니다.

arduino-cli 기준:

- FQBN: `esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB`

### 펌웨어 변경 이력

- **11/24:** 예전 보드용 펌웨어를 S3 1채널 보드에 맞게 이식했습니다.
  - 이름 접두사를 besa-lamp로 변경
  - 릴레이 핀을 GPIO47로 변경
  - besa-lamp1~64용 인증서 새로 발급
- **11/30:** Wi-Fi 절전을 끄고 USB 출력 대기를 없앴습니다. 11대 모두 적용했습니다.
  - ping: 평균 45ms(최대 390ms) → 평균 11ms(최대 29ms)
  - USB-C를 꽂은 상태에서 생기던 2~4초 응답 지연이 없어졌습니다.

## 5. 자주 하는 작업

필요한 것:

- Python 3과 `pip install pyserial`
- 보드는 USB-C로 PC에 연결합니다. 장치 관리자에서 "USB 직렬 장치(COMx)"로 보입니다.
- 스크립트는 모두 `BESA_LAMP_S3\tools\`에 있습니다.

### 5-1. 보드 상태 확인 / 릴레이 테스트 (USB)

```
python tools\peek.py COM3 STATUS "WIFI STATUS"
python tools\relay_test.py COM3 3        # 3초 켰다가 반드시 끔
```

`STATUS` 결과에서 `wss=up`이면 램프 서버와 연결된 상태입니다.

### 5-2. 릴레이 테스트 (USB 없이, 램프 서버 경유)

램프 서버가 켜져 있어야 합니다.

```powershell
Invoke-RestMethod -Method Put -Uri http://127.0.0.1:8000/boards/besa-lamp1/relays -ContentType 'application/json' -Body '{"mask":1}'   # ON
Invoke-RestMethod -Method Put -Uri http://127.0.0.1:8000/boards/besa-lamp1/relays -ContentType 'application/json' -Body '{"mask":0}'   # OFF
Invoke-RestMethod http://127.0.0.1:8000/boards      # 전체 보드 online 여부
```

### 5-3. 새 보드 추가 (예: 12번)

1. **MAC 확인**
   - esptool 경로: `C:\Users\jerem\AppData\Local\Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe`
   ```
   esptool --port COMx chip-id
   ```
2. **플래시 지우고 펌웨어 업로드**
   - 새 보드는 공장 펌웨어가 들어 있어서 한 번 지우고 올립니다.
   ```
   esptool --port COMx erase-flash
   ```
   - 그다음 Arduino IDE 또는 arduino-cli로 업로드합니다.
3. **DB에 먼저 등록 (channel 1)**
   ```sql
   INSERT INTO lamp_configs (lamp_no, board_name, ip_address, mac_address, channel, poi_id, is_enabled)
   VALUES (12, 'besa-lamp12', '192.168.30.212', '44:BD:8D:xx:xx:xx', 1, NULL, 1);
   ```
   - ⚠️ 보드 설정보다 **DB 등록을 먼저** 해야 합니다.
   - 순서가 바뀌면 RCS가 보드를 자동으로 등록하면서 channel=0, MAC 빈칸으로 넣어 버립니다.
   - 이미 그렇게 들어갔다면 `UPDATE`로 channel=1과 MAC을 고칩니다.
4. **이름과 고정 IP 설정**
   ```
   python tools\provision.py COMx besa-lamp12 192.168.30.212 [SSID] [비밀번호]
   ```
   - SSID 기본값은 s300입니다.
   - 고정 IP는 실제로 쓸 네트워크에 연결된 상태에서만 설정됩니다.
   - "s300 not in scan list"가 나오면 보드를 리셋한 뒤 다시 실행합니다(USB 뺐다 꽂기).
5. **fleet.yaml에 추가**
   - 파일: `server\fleet.yaml`
   - 기존 항목과 같은 형식으로 추가한 뒤 **램프 서버를 재시작**합니다.
   ```yaml
     besa-lamp12:
       label: "12번 램프"   # 192.168.30.212, MAC ..., S3 1CH
       channels:
         1: lamp12
   ```
6. **확인**
   - `relay_test.py`로 테스트하고 `STATUS`에서 `wss=up`인지 봅니다.
   - RCS 화면에서 POI를 지정합니다.

### 5-4. 펌웨어 업데이트 (설정 유지)

1. 먼저 빌드합니다.
   ```
   arduino-cli compile --fqbn <위 FQBN> --build-path C:\besa_build Desktop\BESA_LAMP_S3
   ```
   - 처음 빌드할 때는 3~6분 정도 걸립니다.
2. 보드를 **한 대씩** USB-C로 연결하고 실행합니다.
   ```
   powershell -File tools\upgrade.ps1 -BuildDir C:\besa_build
   ```
   - 꽂힌 보드의 MAC을 DB와 대조해서 몇 번 보드인지 자동으로 확인합니다.
   - 플래시를 지우지 않고 업로드한 뒤, 이름과 IP가 그대로인지 검사합니다.
   - 보드당 약 10초 걸립니다.

### 5-5. 보드 초기화 (폐기, 재사용 시)

```
esptool --port COMx erase-flash
```

- 이름, IP, 펌웨어가 모두 지워집니다.
- 펌웨어를 지운 보드는 전원을 넣어도 네트워크에 붙지 않습니다.
- DB의 해당 줄도 정리합니다.

## 6. 문제 해결

| 증상 | 확인할 것 |
|---|---|
| 딸깍 소리는 나는데 램프가 안 켜짐 | 배선 문제입니다. L선이 COM→NO로 지나가는지, NO/NC를 바꿔 꽂지 않았는지, 피복이 물리지 않았는지 봅니다. 잘 되는 램프로 바꿔 끼워서 램프 문제인지도 나눠 봅니다 |
| 5V 전원을 넣었는데 POWER LED가 꺼져 있음 | 어댑터 출력이 5V인지, +는 "DC 5V +", −는 GND에 들어갔는지 봅니다. USB-C만 꽂았을 때 켜지면 어댑터나 배선 문제입니다 |
| PC에서 COM 포트가 안 잡힘 | 케이블을 끝까지 다시 꽂습니다. 충전 전용 케이블인지 확인합니다. 다른 USB 포트에도 꽂아 봅니다. 그래도 안 되면 보드 USB 불량일 수 있습니다 |
| `wss=down` | 업로드나 재부팅 직후라면 몇 초 기다립니다. 계속 down이면 램프 서버(:8000)가 켜져 있는지 확인합니다 |
| Wi-Fi 신호 약함 (-65dBm 이하) | 안테나가 달려 있는지 봅니다. 금속 박스 안이면 안테나를 밖으로 뺍니다. 안테나를 단 뒤 -69 → -43dBm으로 좋아진 사례가 있습니다 |
| RCS에 "N번 램프" 이름이 안 보임 | fleet.yaml을 고친 뒤 램프 서버를 재시작했는지 확인합니다 |
| DB에 channel=0으로 등록됨 | RCS 자동 등록 때문입니다. `UPDATE lamp_configs SET channel=1, mac_address='...' WHERE lamp_no=N;`로 고칩니다 |

## 7. 남은 작업

- [ ] 11대 전원을 넣은 상태에서 전체 online 여부와 응답 속도 확인
- [ ] 램프 서버 재시작 후 RCS 화면에서 11대 ON/OFF 통합 테스트
- [ ] 리눅스 서버(192.168.30.53)에 램프 서버 재배포
  - 새 인증서(`wss_server.crt`), `fleet.yaml`, 연결 수정본 반영
  - 서버 DB의 램프 목록을 besa 1~11로 교체
  - 서버 PC 접속 가능 여부부터 확인 필요
- [ ] 현장(고객사) 설치 시 현장 Wi-Fi와 IP로 11대 재설정, DB와 fleet.yaml 반영
- [ ] 리눅스에서 작업할 경우
  - 시리얼 포트는 `/dev/ttyACM*`입니다.
  - 사용자를 `dialout` 그룹에 추가해야 합니다.
  - `upgrade.ps1`은 Windows 전용입니다.
