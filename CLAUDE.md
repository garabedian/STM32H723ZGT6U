# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**STM32H723ZGT6U** - LED Control Application for STM32H7 Nucleo Board

- **MCU**: STM32H723ZGTx (Cortex-M7, up to 550MHz, LQFP144 package)
- **MCU Family**: STM32H7 (high-performance)
- **CubeMX Version**: 6.12.0
- **Toolchain**: ARM GCC 13.3.1
- **IDE**: STM32CubeIDE 1.18.0

This project implements LED control with multiple animation modes (blinking, breathing, chasing, Morse SOS, random) controlled by a user button, plus a hardware PWM test signal generator on PA8.

## Building the Project

### Using STM32CubeIDE GUI
Open the project in STM32CubeIDE and use Project → Build Project (Ctrl+B).

### Headless Build (Command Line)

From the STM32CubeIDE installation directory (`C:\ST\STM32CubeIDE_1.18.0\STM32CubeIDE`):

```bash
# Build Debug configuration
.\headless-build.bat -data "C:\Users\%USERNAME%\STM32CubeIDE\workspace_1.18.0" -import "C:\projects\c++\stm32\stm32h723zgt6u"
.\headless-build.bat -data "C:\Users\%USERNAME%\STM32CubeIDE\workspace_1.18.0" -build STM32H723ZGT6U/Debug

# Clean build
.\headless-build.bat -data "C:\Users\%USERNAME%\STM32CubeIDE\workspace_1.18.0" -cleanBuild STM32H723ZGT6U/Debug
```

Build output is located in `Debug/` directory:
- `STM32H723ZGT6U.elf` - Executable in ELF format (for debugging)
- `STM32H723ZGT6U.bin` - Binary for flashing
- `STM32H723ZGT6U.hex` - Intel HEX format
- `STM32H723ZGT6U.map` - Memory map
- `STM32H723ZGT6U.list` - Assembly listing

## Project Structure

```
STM32H723ZGT6U/
├── .cproject                   # CDT build configuration
├── .project                    # Eclipse project metadata
├── .mxproject                  # CubeMX project metadata
├── STM32H723ZGT6U.ioc         # CubeMX configuration file (open to reconfigure peripherals)
├── STM32H723ZGT6U.launch      # Debug configuration
├── STM32H723ZGTX_FLASH.ld     # Linker script for FLASH execution
├── STM32H723ZGTX_RAM.ld       # Linker script for RAM execution
├── Core/
│   ├── Src/
│   │   ├── main.c             # Main application code (LED modes implementation)
│   │   ├── main.c.orginally_generated  # Backup: Original CubeMX generated code
│   │   ├── main.c.toggling_LEDs_by_Claude  # Backup: Previous version
│   │   ├── stm32h7xx_hal_msp.c  # HAL MSP initialization
│   │   ├── stm32h7xx_it.c     # Interrupt handlers
│   │   ├── syscalls.c         # System calls (newlib)
│   │   ├── sysmem.c           # Memory allocation
│   │   └── system_stm32h7xx.c # System initialization
│   └── Inc/
│       ├── main.h             # Main header
│       ├── stm32h7xx_hal_conf.h  # HAL configuration
│       └── stm32h7xx_it.h     # Interrupt handler declarations
├── Drivers/
│   ├── STM32H7xx_HAL_Driver/  # STM32H7 HAL drivers
│   └── CMSIS/                 # CMSIS core and device headers
└── Debug/                     # Build output directory
```

## Memory Map

The STM32H723ZGT6 has the following memory layout:
- **Flash**: 0x08000000 - 1MB (for program code)
- **DTCM RAM**: 0x20000000 - 128KB (data tightly coupled memory)
- **AXI SRAM**: 0x24000000 - 320KB (main SRAM, used by this project)
- **SRAM1/2/3**: Additional SRAM regions available
- **Backup SRAM**: 0x38800000 - 4KB

This project uses FLASH for code and AXI SRAM (0x24000000) for data/stack/heap.

## Hardware Configuration

### LEDs (Nucleo-144 Board)
- **LD1 (Green)**: PB0 - `LED1_Pin`
- **LD2 (Yellow)**: PE1 - `LED2_Pin`
- **LD3 (Red)**: PB14 - `LED3_Pin`

### User Button
- **B1 (Blue Button)**: PC13 - `USER_BUTTON_Pin`

### Test Signal Output
- **PA8 (TIM1_CH1)**: Hardware PWM test signal generator (Arduino D7 connector on CN12)
  - Default: 5 kHz square wave, 50% duty cycle
  - Rock-solid, hardware-generated (TIM1 advanced timer)
  - Non-blocking, runs independently of main loop

All GPIO pins are configured in `MX_GPIO_Init()` function in `main.c`.

## Application Features

The main application (`Core/Src/main.c`) implements 5 LED animation modes:

1. **MODE_SINGLE_BLINK**: Simple blinking pattern
2. **MODE_BREATHING**: Smooth breathing effect (PWM-like)
3. **MODE_CHASING**: Knight Rider style LED chasing
4. **MODE_MORSE_SOS**: Morse code SOS signal (···---···)
5. **MODE_RANDOM**: Random LED patterns

Modes are cycled by pressing the user button (B1). The button includes debounce logic with a 50ms delay and long-press detection (2 seconds to reset to first mode).

### Hardware PWM Test Signal (PA8)

The project includes a professional-grade test signal generator using TIM1:
- **Output Pin**: PA8 (TIM1_CH1) - Arduino D7 on CN12 connector
- **Current Config**: 5.02 kHz, 50% duty cycle, 0-3.3V
- **Characteristics**: Zero jitter, cycle-accurate, hardware-generated
- **Usage**: Independent test signal for oscilloscope measurements

**Modifying Test Signal** (in `MX_TIM1_Init()` function):
- **Frequency**: Change `Period` value (line ~584)
  - 10 kHz: `Period = 6399`
  - 5 kHz: `Period = 12799` (current)
  - 1 kHz: `Period = 63999`
- **Duty Cycle**: Change `Pulse` value (line ~603)
  - 25% duty: `Pulse = 3200`
  - 50% duty: `Pulse = 6400` (current)
  - 75% duty: `Pulse = 9600`

Complete modification guide with formulas and examples is in `main.c` lines 100-174 and 536-615.

## Modifying Peripheral Configuration

To add or modify peripherals (UART, I2C, SPI, timers, etc.):

1. Open `STM32H723ZGT6U.ioc` in STM32CubeMX (double-click in IDE)
2. Configure peripherals using the graphical interface
3. Generate code (Project → Generate Code)
4. CubeMX will regenerate initialization code while preserving USER CODE sections

**IMPORTANT**: Only edit code between `/* USER CODE BEGIN */` and `/* USER CODE END */` markers in generated files. Code outside these sections will be overwritten on regeneration.

## Debugging

### Debug Configuration
The project includes a debug launch configuration (`STM32H723ZGT6U.launch`) for ST-LINK debugging.

### Starting Debug Session
1. Connect ST-LINK debugger to Nucleo board
2. Run → Debug (F11) in STM32CubeIDE
3. Or use command line: `arm-none-eabi-gdb Debug/STM32H723ZGT6U.elf`

### Common GDB Commands
```
(gdb) target extended-remote localhost:61234  # Connect to GDB server
(gdb) load                                     # Load program to flash
(gdb) monitor reset halt                      # Reset and halt MCU
(gdb) break main                              # Set breakpoint at main
(gdb) continue                                # Resume execution
```

## STM32H7 Architecture Notes

### Key STM32H7 Features
- **Dual-bank Flash**: Supports read-while-write for firmware updates
- **Multiple SRAM regions**: Different RAM areas with different access speeds
- **ART Accelerator**: Instruction cache for Flash access acceleration
- **MPU (Memory Protection Unit)**: Enabled in this project (`MPU_Config()`)
- **FPU**: Double-precision floating-point unit (Cortex-M7)

### Performance Considerations
- **Clock Configuration**: Configured via CubeMX in `SystemClock_Config()`
  - System clock can run up to 550MHz (check current setting in .ioc file)
  - Configure PLL, AHB, APB prescalers in CubeMX
- **Cache**: I-Cache and D-Cache available (check if enabled in `system_stm32h7xx.c`)
- **Memory Access**: DTCM RAM (0x20000000) is fastest for CPU access, AXI SRAM (0x24000000) is used for DMA and bulk storage

### HAL vs LL Drivers
This project uses **HAL (Hardware Abstraction Layer)** drivers:
- HAL provides high-level, easy-to-use APIs
- LL (Low-Layer) drivers available for performance-critical code
- HAL configuration: `Core/Inc/stm32h7xx_hal_conf.h`

### Enabled HAL Modules
Currently enabled in `stm32h7xx_hal_conf.h`:
- `HAL_GPIO_MODULE_ENABLED` - GPIO control (LEDs, buttons)
- `HAL_TIM_MODULE_ENABLED` - Timer/PWM (test signal generation)
- `HAL_DMA_MODULE_ENABLED` - Direct Memory Access
- `HAL_RCC_MODULE_ENABLED` - Clock configuration
- `HAL_CORTEX_MODULE_ENABLED` - Cortex-M7 core features
- `HAL_FLASH_MODULE_ENABLED` - Flash memory operations
- `HAL_PWR_MODULE_ENABLED` - Power management
- `HAL_I2C_MODULE_ENABLED` - I2C communication

When adding new peripherals (UART, SPI, ADC, etc.), uncomment the corresponding `HAL_XXX_MODULE_ENABLED` define in `stm32h7xx_hal_conf.h`.

## Code Style and Conventions

Based on the existing code:
- Function names: PascalCase with module prefix (e.g., `LED_AllOff()`, `Mode_SingleBlink()`)
- Variables: camelCase (e.g., `currentMode`, `buttonPressTime`)
- Constants/Defines: UPPER_SNAKE_CASE (e.g., `LED1_Pin`, `DEBOUNCE_DELAY`)
- Volatile variables for state shared with interrupts
- Comprehensive comments using Doxygen style (`@brief`, `@param`, `@return`)

## Adding New Features

When adding new functionality:

1. **Modify GPIO/Peripherals**: Use STM32CubeMX (.ioc file) to graphically configure
2. **User Code Sections**: Place custom code in USER CODE BEGIN/END sections
3. **Backup Files**: Consider creating backup copies (e.g., `main.c.backup_description`)
4. **Build and Test**: Always rebuild after CubeMX code regeneration
5. **HAL Drivers**: Use HAL APIs consistently (e.g., `HAL_GPIO_WritePin()`, `HAL_Delay()`)

## Architecture Notes

### System Clock
- **Current**: 64 MHz HSI (internal oscillator)
- **Configured in**: `SystemClock_Config()` in `main.c`
- **Tolerance**: ±1% typical for HSI (explains 5.02 kHz vs 5.00 kHz target)
- **For higher accuracy**: Switch to HSE (external crystal) via CubeMX

### Timer Architecture (TIM1)
- **Type**: Advanced Control Timer (supports PWM, complementary outputs, break input)
- **Clock Source**: Derived from system clock (64 MHz)
- **PWM Generation**: Hardware-based, non-blocking
- **Configuration**: `MX_TIM1_Init()` in `main.c`
- **Formula**: `Frequency = TimerClock / (Prescaler + 1) / (Period + 1)`

### Main Loop Structure
The main loop (`while(1)` in `main()`) runs continuously:
1. Check button state (debounced polling every 50ms)
2. Execute current LED mode function (state machine based)
3. 10ms delay to limit loop frequency (~100 Hz)
4. TIM1 PWM runs independently in hardware (no CPU intervention)

All LED mode functions use static variables to maintain state between calls, allowing non-blocking animations.

## Troubleshooting

### Build Errors
- **"unknown type name 'TIM_HandleTypeDef'"**: Enable `HAL_TIM_MODULE_ENABLED` in `stm32h7xx_hal_conf.h`
- **Missing HAL functions**: Check that required HAL module is enabled in `stm32h7xx_hal_conf.h`
- Check toolchain path in project properties
- Verify all drivers are present in `Drivers/` directory
- Clean project and rebuild

### Flash/Debug Issues
- Ensure ST-LINK drivers are installed
- Check ST-LINK firmware is up to date
- Verify Debug configuration uses correct SVD file for STM32H723

### Code Generation Issues
- If CubeMX overwrites custom code, restore from backup files (`.orginally_generated`, `.toggling_LEDs_by_Claude`)
- Always use USER CODE sections for modifications
- Version control `.ioc` file to track configuration changes

### PWM Signal Issues
- **No signal on PA8**: Verify TIM1 is initialized (`MX_TIM1_Init()` called in `main()`)
- **Wrong frequency**: Check `Period` and `Prescaler` values in `MX_TIM1_Init()`
- **Frequency drift**: Normal with HSI (±1%), switch to HSE for better accuracy
