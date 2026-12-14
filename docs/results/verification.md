# Verification Record

## Host logic tests — 2026-12-14

The original submitted `auto.c` and `manual.c` were compiled with GCC 14.2.0 using C11, `-Wall -Wextra -Werror`. The separate test harness returned exit code 0.

- Auto service: 17/17 PASS.
- Manual service: 7/7 PASS.
- Total: 24/24 PASS. See [full output](host-tests.txt).
- [Test harness](../../tests/test_drive_logic.c) and [runner](../../tests/run_host_tests.py).

Tests cover stop/check/forward/turn transitions, 25/10 cm boundary conditions, direction retention, 300 ms turn timing logic, freshness boundary, qualified 401 cm no-echo fallback, PWM, X/Y timeout and parser validity. M05 explicitly checks the existing behavior that RUN remains active without X/Y; it is not a safety certification.

No new MCU target build or hardware test is claimed. No measured scheduling latency or stopping distance is claimed.

## Historical demonstration — November 2026

Three existing edited team videos show real vehicle operation: [auto](../videos/auto-demo.mp4), [joystick](../videos/manual-joystick.mp4), [keys](../videos/manual-keys.mp4). Durations approximately 24.87 s, 18.74 s, 30.30 s. Muted downscaled copies were made for review. These are historical records rather than new controlled test runs.

## Technical scope

- Final source ZIP: 2026-11-17 submitted team project; archive integrity check succeeded.
- Presentation: title date 2026-11-16; 29 slides.
- Logical motor mapping: left TIM3 CH3 / right CH1.
- MotorTask: queue wait up to 10 ms, not a measured fixed periodic deadline.
- The 10-second avoidance interval refreshes the CHECK measurement time window; it is not a permanent fail-stop.
- X/Y timeout exceeds 500 ms; RUN is not subject to this timeout.
- Three qualified no-echo events can produce a 401 cm substitute value.
- 179 selected original files checked against SHA-256 source manifest; generated build artifacts and local debug launch excluded.
