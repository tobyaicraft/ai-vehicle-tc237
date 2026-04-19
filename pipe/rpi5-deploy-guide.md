# RPi5 배포 가이드

## 라즈베리파이 프로젝트 폴더 구조

```
~/project/
  ├── camera_stream.py    ← rc_car_vision/rpi5/camera_stream.py
  ├── uart_server.py      ← rc_car_keyboard/rpi5/uart_server.py
  └── rpi5_start.sh       ← 이 파일 (통합 런처)
```

## 1. RPi5에 파일 배포

### 필요한 파일 3개

| 원본 경로 | RPi5 배포 위치 |
|----------|---------------|
| `rc_car_vision/rpi5/camera_stream.py` | `~/project/camera_stream.py` |
| `rc_car_keyboard/rpi5/uart_server.py` | `~/project/uart_server.py` |
| `pipe/rpi5_start.sh` | `~/project/rpi5_start.sh` |

### SCP로 전송

```bash
# PC에서 실행 (RPi IP에 맞게 변경)
RPI=pi@192.168.0.23

scp rc_car_vision/rpi5/camera_stream.py   $RPI:~/project/
scp rc_car_keyboard/rpi5/uart_server.py   $RPI:~/project/
scp pipe/rpi5_start.sh                    $RPI:~/project/
```

### RPi에서 실행 권한 부여

```bash
chmod +x ~/project/rpi5_start.sh
```

## 2. RPi5 실행

```bash
sudo ~/project/rpi5_start.sh
```

### 실행되는 서비스

| 서비스 | 포트 | 기능 |
|--------|------|------|
| Camera + Blue Detection | HTTP :8000 | MJPEG 스트리밍, 파랑색 인식 |
| UART Command Server | TCP :9000 | PC 키보드 명령 → TC237 |
| Sensor Broadcast | TCP :9001 | TC237 센서 → PC 모니터 |

## 3. PC 클라이언트 실행

### 필요한 파일

```
PC 작업 폴더/
  ├── keyboard_client.py   ← rc_car_keyboard/pc/keyboard_client.py
  ├── sensor_monitor.py    ← rc_car_keyboard/pc/sensor_monitor.py
  └── run.bat              ← pipe/pc_run.bat
```

### 실행

```
run.bat 더블클릭
```

- **키보드 창**: 방향키로 차량 조작
- **센서 모니터 창**: IR/초음파 실시간 시각화

### 카메라 확인

브라우저에서: `http://<RPi_IP>:8000`

## 4. 전체 시스템 구성도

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
└───────────────┬───────────────────┘
                │ UART (115200, 8N1)
┌───────── TC237 (MCU) ─────────────┐
│  ASCLIN0 RX: 차량 명령 (F/B/L/R/S) │
│  ASCLIN0 TX: 센서 (L:xx,R:xx,U:xx) │
│  IR Left (AN1), IR Right (AN12)    │
│  Ultrasonic (Trig=P02.6,Echo=P02.7)│
│  4륜 모터 + PWM 제어               │
└────────────────────────────────────┘
```

## 5. 통신 프로토콜 요약

### TC237 → RPi (UART TX, 100ms 주기)
```
L:2100,R:1850,U:35\r\n
```

### RPi → TC237 (UART RX, 키보드 입력 시)
```
F / B / L / R / S  (1바이트 ASCII)
```

## 6. 의존성

### RPi5
```bash
pip install pyserial opencv-python numpy picamera2
```

### PC
```bash
pip install pyserial pynput matplotlib
```
