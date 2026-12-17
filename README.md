# STM32 FreeRTOS Smart Car

**STM32 FreeRTOS 기반 자동·수동 스마트카 · Embedded Firmware / RTOS**

3방향 초음파 센서 기반 자동 장애물 회피와 Bluetooth 스마트폰 수동 조종을 하나의 FreeRTOS 시스템에 통합한 4WD RC카입니다. 주행 판단은 서비스 계층에 분리하고, 모터 출력은 MotorTask 한 곳에서 관리합니다.

`NUCLEO-F411RE` · `C` · `FreeRTOS` · `STM32 HAL` · `UART` · `PWM` · `EXTI` · `I2C`

**2인 팀 프로젝트** · 2026.11 · 자동 주행 담당 · 11월 17일 제출본 기준

[실물 시연](#1-demo) · [개인 기여도](#2-contribution) · [시스템 설계](#3-system-architecture) · [검증 결과](#6-verification--results) · [빌드 가이드](docs/build.md)

| RTOS 구조 | 자동 주행 로직 | 수동 조종 로직 |
| :---: | :---: | :---: |
| **5 Tasks / 3 Queues** | **17/17 PASS** | **7/7 PASS** |
| 최종 제출 코드 | PC 단위 테스트 | PC 단위 테스트 |

**핵심 설계 판단:** 회피 방향 유지와 회전 후 새 센서값 확인으로 자동 주행 FSM을 구성하고 MotorTask에서 출력을 통합.

**핵심 코드:** [자동 주행 FSM](Core/Src/service/auto/auto.c) · [센서 태스크](Core/Src/ap/task/sensor_task/sensor_task.c) · [모터 제어](Core/Src/ap/task/motor_control_task/motor_control_task.c)

**Notion:** [프로젝트 상세 및 PDF](https://slender-abacus-67e.notion.site/4315d7e0a4f081db81f5d57d8b3ff25f) · [전체 포트폴리오](https://slender-abacus-67e.notion.site/Engineering-Portfolio-4315d7e0a4f0806fae59e16c27ac04a9)  
**검증 자료:** [상세 기록](docs/results/verification.md) · [빌드 가이드](docs/build.md)

## 1. Demo

![실제 제작한 4WD RC카](docs/images/smart-car.png)

[자동 주행 트랙](docs/videos/auto-demo.mp4) · [수동 조이스틱](docs/videos/manual-joystick.mp4) · [수동 방향키](docs/videos/manual-keys.mp4)

11월 팀 프로젝트 시연 기록입니다. 최종 발표자료에 포함된 영상 원본을 재인코딩 없이 제공하며, 거리 오차나 응답 시간의 정량 계측 자료는 아닙니다.

## 2. Contribution

| 구분 | 담당 범위 |
| --- | --- |
| **개인 · 자동 주행** | [FSM 및 장애물 회피](Core/Src/service/auto/auto.c), [초음파 측정 및 유효성 판단](Core/Src/ap/task/sensor_task/sensor_task.c), 자동 PWM 제어, 버튼·LCD·LED·부저 연동 |
| **팀원 · 수동 조종** | 스마트폰 앱, Bluetooth 수동 조종, 조이스틱 및 방향키 계산 |
| **공동 통합** | [MotorTask](Core/Src/ap/task/motor_control_task/motor_control_task.c), 자동/수동 전환, Task·Queue 연계, 차량 동작 시연 |
| **기존 활용** | STM32 HAL, CMSIS, FreeRTOS 및 주변장치 드라이버 |

세부 역할은 기존 발표자료의 담당 구분에 근거하며, 공유 코드의 모든 함수가 한 사람의 독자 구현이라는 의미는 아닙니다.

## 3. System Architecture

```mermaid
flowchart TD
    US[HC-SR04 x3] --> S[SensorTask]
    BTN[Buttons] --> B[ButtonTask]
    BT[HC-06 / USART6 ISR] --> RX[RX queue]
    RX --> C[CommTask]
    C --> CQ[Command queue]
    B --> BQ[Button queue]
    S --> SH[Shared sensor samples]
    SH --> M[MotorTask]
    CQ --> M
    BQ --> M
    C -->|STOP flag| M
    M <--> A[Auto service]
    M <--> N[Manual service]
    M --> L[L298N / TIM3 PWM]
    M --> UI[Shared drive state]
    UI --> D[LcdTask / I2C1]
    M --> W[LED / Buzzer]
```

| Task | 동작 및 역할 |
| --- | --- |
| SensorTask (`defaultTask`) | 다음 초음파 트리거까지 최소 60 ms 간격 유지, 거리 및 상태 저장 |
| ButtonTask | 10 ms 간격 버튼 확인 |
| CommTask | UART 수신 큐 기반 명령 조립 및 해석 |
| MotorTask | 버튼 큐 최대 10 ms 대기 후 제어, 모터 출력 통합 |
| LcdTask | 100 ms 간격 상태 표시 확인 |

큐 용량: `btnQue` 16, `commQueue` 32, `bluetoothRxQueue` 128. 공유 거리 및 주행 상태는 임계 구역을 이용해 보호합니다. 시간 값은 코드 설정이며 실제 스케줄링 지연의 계측값이 아닙니다.

## 4. Hardware & Configuration

| 항목 | 사양 |
| --- | --- |
| MCU / Clock | STM32F411RE / 100 MHz |
| 모터 | L298N, 4개 DC 모터, TIM3 PWM 1 kHz |
| 초음파 | HC-SR04 3개, TIM2 / EXTI |
| Bluetooth | HC-06, USART6 9600 bps |
| 표시 / 경고 | I2C1 LCD, LED 2개, TIM4 CH2 부저 |
| 개발 환경 | STM32CubeIDE, CubeMX 6.18.1, STM32Cube FW_F4 V1.28.3, CMSIS-RTOS V1 |

[최종 핀 매핑 및 빌드 방법](docs/build.md)

## 5. Design & Implementation

### Auto drive — 개인 담당

```mermaid
stateDiagram-v2
    [*] --> STOP
    STOP --> CHECK: Start
    CHECK --> FORWARD: Fresh samples and clear
    FORWARD --> CHECK: Obstacle or invalid sample
    CHECK --> LEFT: Fresh samples, obstacle, left selected
    CHECK --> RIGHT: Fresh samples, obstacle, right selected
    LEFT --> CHECK: 300 ms
    RIGHT --> CHECK: 300 ms
    CHECK --> STOP: Stop request
    FORWARD --> STOP: Stop request
    LEFT --> STOP: Stop request
    RIGHT --> STOP: Stop request
```

| 조건 | 설정 |
| --- | --- |
| 센서 순서 | 중앙 → 좌 → 중앙 → 우 (트리거 간격 최소 60 ms) |
| 정면 / 측면 정지 | ≤25 cm / ≤10 cm |
| 직진 재개 | 정면 >25 cm, 좌우 각각 >10 cm, 정지 이후 측정된 유효값 |
| 회전 | 300 ms 제자리 회전 후 CHECK |
| 자동 PWM | 500 기본, 300–700, 50 단위 순환 |
| 센서 유효 시간 | 350 ms 이하 |

> **핵심 설계 판단 — 회피 방향 유지**  
> 장애물 앞에서 좌우 회피 방향이 반복적으로 바뀌는 문제를 해결하기 위해 처음 선택한 방향을 직진 재개까지 유지합니다. 300 ms 회전 후 정지하고 새로 측정된 거리로 판단합니다.

정상 측정 이력이 있는 센서에서 ECHO가 Low인 무응답이 3회 연속 확인되고 데이터가 유효 시간 이내라면 401 cm 대체값을 사용합니다. 모든 무응답이 안전 정지로 이어지는 것은 아닙니다.

### Manual drive & integration — 팀원 및 공동 통합

Bluetooth UART 수신 ISR은 바이트를 큐로 전달하고 CommTask에서 `X`, `Y`, `K`, `M`, `RUN`, `STOP`, `SPD` 명령을 해석합니다. STOP 및 통신 오류 요청은 공유 플래그로 전달해 MotorTask가 대기 명령을 폐기하고 모터를 정지시킵니다.

모드 변경 시 모터 정지, 상태 초기화, LED 전환, 자동 PWM 기본값 복구 및 명령 큐 정리를 수행합니다. 수동 X/Y 입력의 500 ms 초과 타임아웃은 RUN 직진 전체에 적용되는 기능이 아닙니다.

## 6. Verification & Results

| 검증 대상 | 결과 | 확인 범위 |
| --- | --- | --- |
| 자동 주행 서비스 | **17/17 PASS** | PC 단위 테스트: 상태 전이, 임계 거리, 회피 방향, 유효값 |
| 수동 조종 서비스 | **7/7 PASS** | PC 단위 테스트: PWM 계산, X/Y 타임아웃, 명령 해석 |
| 자동 / 수동 실물 주행 | 영상 확인 | 11월 기존 시연 3종 |
| 원본 보존 | **179/179 일치** | 제출본에서 선별한 파일 SHA-256 |
| 전체 MCU 재빌드 | **PASS · 0 errors / 0 warnings** | 12월 14일 STM32CubeIDE Clean Build, ELF 생성 |

### STM32CubeIDE 재빌드 · 2026.12.14

GitHub 등록용 프로젝트를 별도 작업 공간에 가져와 Clean Build를 수행했습니다. 기존 펌웨어 소스를 수정하거나 CubeMX 코드를 재생성하지 않고 ELF 생성까지 완료했습니다.

| ELF 섹션 | 크기 (bytes) |
| --- | ---: |
| text | 40,984 |
| data | 104 |
| bss | 18,896 |

빌드 콘솔: **0 errors, 0 warnings** · 4.470초. 이번 검증은 컴파일·링크까지이며, 새 펌웨어의 실물 주행 재검증은 수행하지 않았습니다.

[테스트 실행 코드](tests/) · [실행 로그](docs/results/host-tests.txt) · [검증 범위](docs/results/verification.md)

## 7. Troubleshooting

| 문제 | 원인 및 개선 |
| --- | --- |
| 장애물 회피 중 반복 회전 | 회피 방향 변화 및 재측정 시점 검토 → 방향 유지, 회전 후 새 거리 확인 |
| 실제 좌우 회전 방향 불일치 | 논리 채널과 실제 모터 연결 비교 → 최종 핀 매핑에 반영 |
| 수동 조작 불편 | 정지 잠금 대신 X/Y 입력 타임아웃 방식으로 변경 (팀 프로젝트 기록) |

## 8. Build & Reproduce

[빌드 가이드](docs/build.md)에서 기존 STM32CubeIDE 프로젝트 가져오기 및 PC 단위 테스트 방법을 확인할 수 있습니다.

```text
stm32-freertos-smart-car/
├── Core/          # Application, Service, Driver, HAL 연동
├── Drivers/       # CMSIS / STM32 HAL
├── Middlewares/   # FreeRTOS
├── app/           # 팀원 구현 MIT App Inventor 프로젝트
├── tests/         # PC 제어 로직 단위 테스트
├── docs/          # 빌드·검증·사진·영상·출처
└── *.ioc / *.ld   # CubeMX 및 링커 설정
```

## 9. Limitations & Next Steps

- PC 테스트는 자동/수동 서비스만 검증하며 ISR, 실제 RTOS 스케줄링, 모터·센서 전기적 동작을 재현하지 않습니다.
- 센서 무응답 대체값, RUN 직진 통신 중단 대응, 전체 회피 시간 제한의 안전 정책은 추가 개선 과제입니다.
- 실차 거리 오차, 응답 시간, 장시간 반복 주행의 정량 검증은 미수행입니다.

## 10. Source & Attribution

2인 팀 프로젝트의 최종 제출 소스를 기준으로 정리했습니다. 직접 구현, 공동 통합, 팀원 구현 및 제공 라이브러리의 범위를 구분합니다. 기존 저작권과 라이선스 표기는 유지했으며 별도 포괄 라이선스를 부여하지 않습니다. 팀 공동 자료 및 제3자 자료의 공개·재배포 권한은 별도 확인해야 합니다.

[소스 출처 및 검토](docs/source-review.md)
