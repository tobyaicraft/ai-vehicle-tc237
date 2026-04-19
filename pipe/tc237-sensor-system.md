# TC237 센서 시스템 — 개발 보고서

## 1. 프로젝트 개요

TC237 Application Kit 기반 AI 차량 플랫폼에 3종 센서를 구현하고, UART를 통해 PC/RPi로 실시간 모니터링하는 시스템을 구축하였다.

---

## 2. 하드웨어 구성

### 2.1 MCU 보드
- **MCU**: Infineon AURIX TC237 (TC23A family)
- **보드**: TC237 Application Kit
- **Crystal**: 20MHz, PLL 200MHz
- **VAREF**: 5V (R122 실장)

### 2.2 센서

| 센서 | 모델 | 출력 | 측정 범위 | 동작 전압 |
|------|------|------|----------|----------|
| 적외선 거리 센서 (좌) | GP2Y0A21YK0F | 아날로그 (0.4~3.1V) | 10~80cm | 5V |
| 적외선 거리 센서 (우) | GP2Y0A21YK0F | 아날로그 (0.4~3.1V) | 10~80cm | 5V |
| 초음파 거리 센서 (전면) | HC-SR04 | 디지털 펄스 폭 | 2~400cm | 5V |

### 2.3 통신
- **ASCLIN0** (P15.2 TX / P15.3 RX): RPi5 차량 제어 명령 + 센서 데이터 (예정)
- **ASCLIN1** (P15.4 TX / P15.5 RX): PL2303 USB-TTL 또는 RPi5 센서 데이터
- **UART 설정**: 115200 baud, 8N1

### 2.4 전원

| 전원 | 소스 | 부하 |
|------|------|------|
| 3.3V (V_UC) | TC237 보드 X102 핀 2 | (가변저항 테스트용, 제거됨) |
| **5V** | **RPi5 GPIO 핀 2 or 4** | IR 센서 x2, HC-SR04 (~90mA) |
| GND | 공통 | 모든 센서, 통신 |

> **주의**: VCC_IN은 전원 입력 핀 (출력 불가). 모터드라이버 5V 대신 **RPi5 5V** 사용 시 센서 전원이 안정적.

---

## 3. 핀맵

### 3.1 센서 핀 배치

| 기능 | 핀 | 커넥터 | 모듈 | 비고 |
|------|-----|--------|------|------|
| IR 좌 (Vout) | AN1 | X102 핀 11 | VADC Group 0, Ch 1 | 아날로그 입력 |
| IR 우 (Vout) | AN12 | X103 핀 40 | VADC Group 1, Ch 0 | 아날로그 입력 |
| 초음파 Trig | P02.6 | X103 핀 19 | GPIO 출력 | 10us HIGH 펄스 |
| 초음파 Echo | P02.7 | X103 핀 20 | GTM TIM0_7 입력 캡처 | 펄스 폭 측정 |

### 3.2 UART 핀 배치

| 기능 | 핀 | 모듈 | 용도 |
|------|-----|------|------|
| UART0 TX | P15.2 | ASCLIN0 | RPi5 차량 제어 명령 수신용 |
| UART0 RX | P15.3 | ASCLIN0 | RPi5 차량 제어 명령 수신용 |
| UART1 TX | P15.4 | ASCLIN1 | PL2303 또는 RPi5 센서 데이터 전송 |
| UART1 RX | P15.5 | ASCLIN1 | PL2303 또는 RPi5 (미사용) |

### 3.3 전체 ISR 우선순위 맵

| ISR | Priority | Module |
|-----|----------|--------|
| STM0 | 10 | Drv_Stm |
| ASCLIN0 RX/TX/ER | 20/21/22 | Drv_Uart (ASCLIN0) |
| ASCLIN1 RX/TX/ER | 30/31/32 | Drv_Uart (ASCLIN1) |

### 3.4 전체 사용 핀 요약

| 기능 | 핀 |
|------|-----|
| LED1 | P13.0 |
| CAN TX/RX | P20.8 / P20.7 |
| UART0 TX/RX | P15.2 / P15.3 |
| UART1 TX/RX | P15.4 / P15.5 |
| PWM FL/FR | P33.4 / P33.5 |
| PWM RL/RR | P02.4 / P02.5 |
| TIM 캡처 | P02.0 |
| Motor FL Dir | P33.2, P33.3 |
| Motor FR Dir | P33.1, P33.12 |
| Motor RL Dir | P00.0, P00.1 |
| Motor RR Dir | P00.2, P00.3 |
| IR Left (AN1) | P40.1 (X102 핀 11) |
| IR Right (AN12) | P41.0 (X103 핀 40) |
| Ultrasonic Trig | P02.6 (X103 핀 19) |
| Ultrasonic Echo | P02.7 (X103 핀 20) |

---

## 4. 소프트웨어 아키텍처

### 4.1 드라이버 파일 구조

| 파일 | 역할 |
|------|------|
| `Drv_Int.c/h` | Watchdog 비활성화, CPU 동기화 |
| `Drv_Dio.c/h` | GPIO — LED + 모터 방향 제어 |
| `Drv_Stm.c/h` | STM0 1ms 타이머 인터럽트 |
| `Drv_Can.c/h` | CAN Node0 500kbps |
| `Drv_Pwm.c/h` | GTM TOM PWM 4ch + TIM 입력 캡처 |
| `Drv_Uart.c/h` | ASCLIN0 (RPi) + ASCLIN1 (PL2303/RPi) UART |
| `Drv_Adc.c/h` | VADC — IR 센서 2ch (Group0 Ch1 + Group1 Ch0) |
| `Drv_Ultrasonic.c/h` | HC-SR04 — Trig GPIO + Echo TIM0_7 캡처 |
| `App_Scheduler.c/h` | 1ms/10ms/100ms 협력식 스케줄러 |
| `App_Vehicle.c/h` | 차량 명령 → 4륜 모터 제어 |
| `Cpu0_Main.c` | 초기화 + 메인 루프 |

### 4.2 초기화 순서 (Cpu0_Main.c)

```c
DrvInt_Init();          // Watchdog 비활성화
DrvDio_Init();          // GPIO (LED + Motor dir)
DrvCan_Init();          // CAN Node0
DrvPwm_Init();          // PWM 4ch + TIM capture
DrvUart_Init();         // ASCLIN0 (RPi)
DrvUart1_Init();        // ASCLIN1 (PL2303/RPi)
DrvAdc_Init();          // VADC (IR Left + IR Right)
DrvUltrasonic_Init();   // HC-SR04 (Trig + Echo)
DrvSTM_Init();          // STM0 1ms timer
Scheduler_init();       // Vehicle app init
IfxCpu_enableInterrupts();
```

### 4.3 스케줄러 태스크

| 주기 | 태스크 |
|------|--------|
| 1ms | Reserved |
| 10ms | CAN RX, LED 제어, UART0 RX (차량 명령), 모터 제어, TIM 캡처 |
| 100ms | CAN TX, 초음파 Trigger, IR+초음파 센서 읽기, UART1 센서 데이터 전송 |

---

## 5. UART 프로토콜

### 5.1 센서 데이터 (TC237 → PC/RPi) — ASCLIN1

**형식**: `L:xxxx,R:xxxx,U:xxx\r\n` (대문자)

| 필드 | 설명 | 값 범위 | 단위 |
|------|------|---------|------|
| L | 왼쪽 IR 센서 (ADC raw) | 0 ~ 4095 | ADC 12-bit |
| R | 오른쪽 IR 센서 (ADC raw) | 0 ~ 4095 | ADC 12-bit |
| U | 전면 초음파 거리 | 2 ~ 400 | cm |

**전송 주기**: 100ms (10Hz)

**예시**:
```
L:2100,R:1850,U:35
L:1031,R:1044,U:22
```

> **주의**: 센서 프로토콜 문자(L/R)가 차량 명령(L/R)과 겹침.
> RPi uart_server.py가 에코백하면 TC237이 차량 명령으로 오인식.
> 해결: 소문자(`l:,r:,u:`) 변경 또는 RPi에서 에코백 방지 필요.

### 5.2 차량 제어 명령 (RPi → TC237) — ASCLIN0

**형식**: 1바이트 ASCII (대문자)

| 명령 | 동작 |
|------|------|
| `F` | 전진 (FORWARD) |
| `B` | 후진 (REVERSE) |
| `L` | 좌회전 (SPIN_LEFT) |
| `R` | 우회전 (SPIN_RIGHT) |
| `S` | 정지 (STOP) |

---

## 6. 센서 변환 공식

### 6.1 IR 센서 (GP2Y0A21YK0F)

```
전압(V) = ADC값 / 4095 * 5.0   (VAREF = 5V)
거리(cm) = 29.988 * 전압^(-1.173)   (10~80cm 유효)
```

### 6.2 초음파 센서 (HC-SR04)

```
거리(cm) = Echo 펄스 폭(us) / 58
```

MCU에서 TIM0_7 캡처로 측정:
```
펄스 폭(us) = TIM_GPR0_ticks / TIM_clock_freq * 1,000,000
거리(cm) = 펄스 폭(us) / 58
```

---

## 7. 배선도

### 7.1 IR 센서 배선

```
[RPi5 5V (핀 2/4)] ──┬── 왼쪽 IR VCC (빨간선)
                      └── 오른쪽 IR VCC (빨간선)

[공통 GND] ───────────┬── 왼쪽 IR GND (검정선)
                      └── 오른쪽 IR GND (검정선)

[X102 핀 11 AN1]  ──── 왼쪽 IR Vout (노란선)
[X103 핀 40 AN12] ──── 오른쪽 IR Vout (노란선)
```

### 7.2 초음파 센서 배선

```
[RPi5 5V (핀 2/4)] ──── HC-SR04 VCC
[공통 GND]         ──── HC-SR04 GND
[X103 핀 19 P02.6] ──── HC-SR04 Trig
[X103 핀 20 P02.7] ──── HC-SR04 Echo (전압 분배기 권장: 1K+2K)
```

### 7.3 PL2303 USB-TTL 배선 (디버깅용, RPi와 교체 가능)

```
[X102 P15.4 TX] ──── PL2303 흰색 (RXD) 또는 RPi RX (GPIO5, 핀29)
[X102 P15.5 RX] ──── PL2303 녹색 (TXD) 또는 RPi TX (GPIO4, 핀7)
[GND]           ──── PL2303 검정색 (GND) 또는 RPi GND
PL2303 빨간색 (VCC) → 연결 안함!
```

### 7.4 RPi5 UART 연결 (ttyAMA2)

```
[TC237 P15.4 ASCLIN1 TX] ──── RPi5 GPIO 5 (핀 29, RX)
[TC237 P15.3 ASCLIN0 RX] ──── RPi5 GPIO 4 (핀 7, TX)
[공통 GND]               ──── RPi5 GND (핀 6)
```

---

## 8. 전체 시스템 구성도

### 8.1 최종 구조

```
┌─────────── PC (노트북) ───────────┐
│                                    │
│  keyboard_client.py ──TCP:9000──┐  │
│  sensor_monitor.py  ◄─TCP:9001─┤  │
│  브라우저           ◄─HTTP:8000─┤  │
└────────────────────────────────┼──┘
                                 │ WiFi
┌──────── RPi5 (차량 탑재) ──────┼──┐
│                                │  │
│  rpi5_start.sh                 │  │
│   ├── uart_server.py ──────────┘  │
│   │    ├─ TCP:9000 명령 수신       │
│   │    ├─ TCP:9001 센서 브로드캐스트│
│   │    └─ UART /dev/ttyAMA2       │
│   └── camera_stream.py            │
│        ├─ HTTP:8000 MJPEG 스트림   │
│        └─ 파랑색 OpenCV 인식       │
│                                    │
│  5V 전원 (핀2/4) → IR센서, HC-SR04 │
└───────────────┬───────────────────┘
                │ UART (115200, 8N1)
┌───────── TC237 (MCU) ─────────────┐
│  ASCLIN0 RX: 차량 명령 (F/B/L/R/S) │
│  ASCLIN1 TX: 센서 (L:xx,R:xx,U:xx) │
│  IR Left (AN1), IR Right (AN12)    │
│  Ultrasonic (Trig=P02.6,Echo=P02.7)│
│  4륜 모터 + PWM 제어               │
└────────────────────────────────────┘
```

### 8.2 RPi5 실행 방법

```bash
# RPi SSH 접속
ssh toby@192.168.30.32

# 통합 실행
sudo ~/project/rpi5_start.sh
```

### 8.3 PC 실행 방법

```bash
# 센서 모니터 (별도 창)
start python sensor_monitor.py 192.168.30.32 9001

# 키보드 조작
python keyboard_client.py 192.168.30.32 9000

# 카메라 확인
브라우저: http://192.168.30.32:8000
```

---

## 9. PC 모니터링 도구

### 9.1 PL2303 직결용 (`tools/adc_monitor.py`)

```bash
pip install pyserial matplotlib
python tools/adc_monitor.py
```
- PL2303 USB-TTL 직접 연결 시 사용
- 시리얼 115200, 8N1
- PL2303 COM 포트 자동 감지

### 9.2 WiFi용 (`rc_car_keyboard/pc/sensor_monitor.py`)

```bash
pip install pyserial pynput matplotlib
python sensor_monitor.py 192.168.30.32 9001
```
- RPi5 경유 WiFi 수신
- TCP:9001 접속

---

## 10. 트러블슈팅 기록

### 10.1 VADC AN 번호 매핑 주의
- 커넥터 라벨과 VADC 채널이 다를 수 있음 (U101D 멀티플렉서)
- AN0 (커넥터) = VADC Group 0, Channel 0
- AN1 (커넥터) = VADC Group 0, Channel 1
- **AN12 (커넥터) = VADC Group 1, Channel 0** (12-12=0, NOT Channel 4)
- 각 그룹은 12채널 (CH0~CH11)

### 10.2 X102 VCC_IN vs V_UC
- **VCC_IN** (핀 1): 전원 입력 핀, 부하 연결 시 전압 강하 → 사용 불가
- **V_UC** (핀 2): 3.3V 출력, 소전류 부하 가능

### 10.3 센서 프로토콜 충돌
- 센서 데이터 `L:`, `R:` 의 대문자가 차량 명령 `L`, `R`과 동일
- RPi uart_server.py가 에코백 시 TC237이 명령으로 오인식하여 차량이 스스로 움직임
- **해결**: 소문자 프로토콜 또는 RPi 에코백 방지

### 10.4 센서 전원 불안정
- 모터드라이버 5V는 배터리 상태에 따라 불안정 → IR 센서 값 흔들림
- **해결**: RPi5 5V (GPIO 핀 2/4)에서 센서 전원 공급 → 안정적

### 10.5 HC-SR04 Echo 5V 문제
- Echo 출력 5V, TC237 GPIO 입력 3.3V
- 전압 분배기 (1K+2K) 권장, 없이도 테스트 가능하나 장기 사용 시 위험

### 10.6 초음파 TIM 캡처 이슈
- TIM PWM measurement 모드에서 HC-SR04 단일 펄스 캡처 시 NEWVAL 이벤트가 안 발생할 수 있음
- 이전 테스트에서는 정상 동작 확인, 간헐적 0cm 출력 시 MCU 리셋 필요

---

## 11. 주의사항

1. **iLLD 라이브러리** (`Libraries/` 디렉토리)는 절대 수정 금지
2. **IfxStdIf_DPipe.c, IfxStdIf_Pos.c**는 빌드에서 제외 (ASCLIN 링커 에러 방지)
3. **IfxStm_enableOcdsSuspend()** 사용 금지 (miniWiggler 디버거에서 STM freeze)
4. **GTM FUPD_CTRL**: iLLD TOM init 후 FUPD_CTRL 비활성화 필요 (shadow transfer 문제)
5. **RPi5 접속 정보**: `ssh toby@192.168.30.32`
