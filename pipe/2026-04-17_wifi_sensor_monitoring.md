# 2026-04-17 — PC ↔ RPi5 ↔ TC237 WiFi 센서 모니터링 구축

## 목표

기존 PL2303 USB-TTL 기반 센서 모니터링을 RPi5 WiFi 경유로 전환.

```
[이전]  TC237 ──ASCLIN1──► PL2303 ──USB──► PC (adc_monitor.py)

[목표]  TC237 ──ASCLIN0──► RPi5 ──WiFi:9001──► PC (sensor_monitor.py)
        TC237 ◄─ASCLIN0─── RPi5 ◄─WiFi:9000── PC (keyboard_client.py)
        + PL2303(ASCLIN1) 병행 유지 (디버깅용)
```

---

## 완료한 작업

### 1. TC237 (`ai-vehicle-tc237`)
- `Drv_Uart.h/c`: `DrvUart_WriteString()` 추가 (ASCLIN0용) — **함수 남겨둠**
- `App_Scheduler.c` Task_100ms:
  - 초기: ASCLIN0+ASCLIN1 양쪽으로 센서 라인 송신
  - **현재: ASCLIN1 단독 송신으로 원복** (ultrasonic 이슈 디버깅 목적)
- 포맷: `l:xxxx,r:xxxx,u:xxx\r\n` (소문자)

### 2. RPi5 (`ai-vehicle-soc/rc_car_keyboard/rpi5/uart_server.py`)
- UART reader 스레드 추가 → TC237 센서 라인 수신
- 신규 TCP 서버 포트 **9001** → 센서 브로드캐스트
- 기존 9000 명령 서버 유지, `uart_write_lock` 추가
- 실행: `sudo python3 uart_server.py`

### 3. PC (`ai-vehicle-soc/rc_car_keyboard/pc/sensor_monitor.py`)
- `adc_monitor.py` UI 재사용, Serial → TCP 클라이언트 변경
- 실행: `python sensor_monitor.py 192.168.30.32 9001`
- 파싱: 소문자 `l:/r:/u:` 매칭

---

## 배선 (최종)

| 방향 | TC237 | RPi5 | 용도 |
|------|-------|------|------|
| RPi → TC237 | P15.3 (X102 pin 28, ASCLIN0 RX) | pin 7 (GPIO 4 TX) | 명령 F/B/L/R/S |
| TC237 → RPi | **P15.4 (X102 pin 29, ASCLIN1 TX)** | **pin 29 (GPIO 5 RX)** | 센서 데이터 |
| GND | GND | pin 6 / 9 | 공통 접지 |

- 현재 RPi5는 TC237의 **ASCLIN1(PL2303용 UART)** 에서 센서를 받음
- ASCLIN0 경로는 사용 안 함 (송신 코드도 원복됨)
- PL2303는 병행 디버깅 가능

## RPi5 환경

- OS: Raspberry Pi OS Bookworm (RPi5)
- UART: `/dev/ttyAMA2` (`dtoverlay=uart2-pi5` → GPIO 4/5)
- `sudo systemctl stop serial-getty@ttyAMA2.service` 수행 (getty 해제)
- IP: `192.168.30.32` (현재 기준)

### RPi5 raw 수신 테스트 (성공 확인됨)
```bash
stty -F /dev/ttyAMA2 115200 raw -echo
cat /dev/ttyAMA2
# → l:1009,r:908,u:2
# → l:1052,r:896,u:2
# ...
```

---

## 미해결 이슈 — Ultrasonic `u:2` 고정

### 증상
- IR(`l:`, `r:`) ADC 값은 정상 변동
- Ultrasonic(`u:`)만 계속 `2` (= `Drv_Ultrasonic.c:84`의 최소 클램프값)
- PL2303, RPi5 경로 **양쪽 모두 동일** → RPi5 중계 문제 아님, TC237 측 문제

### 해석
`u:2` = `if (dist < 2.0f) dist = 2.0f;` 클램프가 매 cycle 걸림
= **매우 짧은 펄스**(116us 미만)가 GPR0에 캡처됨
= Echo 엣지가 들어오긴 하지만 HIGH width가 거의 0

### 시도한 것
1. ASCLIN0 송신 추가 → 원복 (무관 확인)
2. 배선 재확인 권장

### 의심 순서
1. HC-SR04 Echo 배선 접촉 불량 / 점퍼선 헐거움
2. Echo 5V → P02.7(3.3V) **전압 분배기(1kΩ+2kΩ) 누락** 또는 접촉 불량
3. HC-SR04 VCC 5V 공급 불량
4. Drv_Ultrasonic.c의 TIM0_7 설정 자체 이슈 (최후 의심)

### 펌웨어 관련 확인 완료 사항
- `Cpu0_Main.c` 초기화 순서: `DrvPwm_Init` → `DrvUltrasonic_Init` 순
- `DrvPwm_Init`이 `IfxGtm_Cmu_enableClocks(... CLK0 + FXCLK)` 호출 (line 117-118)
  → `DrvUltrasonic_Init`에서 `getCaptureClockFrequency` 호출 시 CMU 이미 활성
- PWM/Ultrasonic 모두 `IfxGtm_Cmu_Clk_0` 사용, 100MHz 설정
- 초기 커밋 상태(`671826a`)에는 Drv_Ultrasonic.c 없음 (untracked) — 비교 불가

---

## 다음에 할 일

1. **HC-SR04 물리 점검**
   - 4핀(VCC/GND/Trig/Echo) 모두 단단히 꽂혔는지
   - 전압 분배기 저항 실장 확인 (필수)
   - VCC가 **5V** 인지 (3.3V면 송신 안됨)
2. 배선 OK인데도 u:2면 펌웨어 디버깅:
   - UART로 `dutyTicks` raw 값과 `echoClockFreq` 도 같이 송신해서 확인
   - 필요 시 Drv_Ultrasonic.c 로직 재검토

---

## 파일 변경 요약 (uncommitted)

```
ai-vehicle-tc237/
  M App_Scheduler.c        (Task_100ms: 소문자 l:/r:/u:, ASCLIN1 단독 송신)
  M Cpu0_Main.c            (Drv_Ultrasonic 초기화 추가)
  M Drv_Uart.c             (ASCLIN1 추가, DrvUart_WriteString 추가)
  M Drv_Uart.h
  ?? Drv_Adc.c/h
  ?? Drv_Ultrasonic.c/h

ai-vehicle-soc/
  M rc_car_keyboard/rpi5/uart_server.py      (9001 센서 브로드캐스트)
  A rc_car_keyboard/pc/sensor_monitor.py     (WiFi 기반 PC 모니터)
```
