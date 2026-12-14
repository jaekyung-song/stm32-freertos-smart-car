# Build & Reproduce

## STM32CubeIDE

- Original project name: `20261113_RTOS_Car_Auto_Manual`
- MCU: STM32F411RE, system clock 100 MHz
- CubeMX 6.18.1 / STM32Cube FW_F4 V1.28.3
- Keep original project metadata, `.ioc`, linker scripts, `Core`, `Drivers`, `Middlewares`.

1. Extract the repository to a local folder.
2. Open STM32CubeIDE → File → Import → General → Existing Projects into Workspace.
3. Select the repository root and import the detected project.
4. Select Debug, then Project → Clean and Build Project.
5. Confirm compiler/linker output before connecting hardware. Do not regenerate CubeMX code unless necessary.
6. To program hardware, verify wiring, power and common ground, suitable signal levels and motor direction first. Test with wheels lifted before track testing.

The original submission contains prior build output; this package omits it. On 2026-12-14 the repository package was imported into a separate STM32CubeIDE workspace and successfully clean-built: 0 errors, 0 warnings, ELF generated. See [verification record](results/verification.md#stm32-target-clean-build--2026-12-14). No new hardware programming or track test was performed.

## Pin map (final logical mapping)

| Function | Pin / channel |
| --- | --- |
| Left motor | PC8 TIM3 CH3; PA5 / PA6 |
| Right motor | PC6 TIM3 CH1; PB6 / PA7 |
| Left sensor | PB10 TRIG; PA8 ECHO |
| Center sensor | PB5 TRIG; PB4 ECHO |
| Right sensor | PB3 TRIG; PA10 ECHO |
| Mode / Start-stop / Auto speed | PC0 / PC1 / PC2 |
| HC-06 | PA11 USART6 TX; PA12 USART6 RX |
| LCD | PB8 I2C1 SCL; PB9 SDA |
| Manual / Auto LED | PB13 / PB14 |
| Buzzer | PB7 TIM4 CH2 |

Check actual wiring before powering the hardware. Timer compare values are not measured vehicle speed.

## Host tests

Requires Python 3 and a C compiler (GCC by default; set `CC` to an installed compiler if necessary).

```sh
python tests/run_host_tests.py
```

This compiles the unchanged original `auto.c` and `manual.c` against a separate test harness. It does not emulate HAL, FreeRTOS, interrupts, or the vehicle.
