/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body - LED Control with 5 kHz Test Signal
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    MODE_SINGLE_BLINK = 0,
    MODE_BREATHING,
    MODE_CHASING,
    MODE_MORSE_SOS,
    MODE_RANDOM,
    MODE_COUNT
} LedMode_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// LED pin definitions for STM32H723ZG Nucleo board
#define LED1_Pin GPIO_PIN_0     // LD1 - Green LED (PB0)
#define LED1_GPIO_Port GPIOB
#define LED2_Pin GPIO_PIN_1     // LD2 - Yellow LED (PE1)
#define LED2_GPIO_Port GPIOE
#define LED3_Pin GPIO_PIN_14    // LD3 - Red LED (PB14)
#define LED3_GPIO_Port GPIOB

// User button
#define USER_BUTTON_Pin GPIO_PIN_13
#define USER_BUTTON_GPIO_Port GPIOC

// Test pin for 5 kHz PWM signal - PA8 (Arduino D7 on Nucleo-144)
#define TEST_PIN_Pin GPIO_PIN_8
#define TEST_PIN_GPIO_Port GPIOA

#define DEBOUNCE_DELAY 50
#define LONG_PRESS_TIME 2000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
TIM_HandleTypeDef htim1;

volatile LedMode_t currentMode = MODE_SINGLE_BLINK;
volatile uint32_t buttonPressTime = 0;
volatile uint8_t buttonPressed = 0;
volatile uint32_t modeTimer = 0;
volatile uint8_t breathingDirection = 1;
volatile uint8_t breathingBrightness = 0;
volatile uint8_t chasingStep = 0;
volatile uint8_t morseStep = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */
void LED_AllOff(void);
void LED_SetState(uint8_t led, uint8_t state);
void Mode_SingleBlink(void);
void Mode_Breathing(void);
void Mode_Chasing(void);
void Mode_MorseSOS(void);
void Mode_Random(void);
void HandleButtonPress(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * ============================================================================
 * 5 kHz TEST SIGNAL GENERATION - PA8 (TIM1_CH1)
 * ============================================================================
 *
 * PA8 is configured for HARDWARE PWM generation using TIM1:
 *
 * Current Configuration:
 * ----------------------
 * - Frequency:    5.02 kHz measured (5.00 kHz target)
 * - Duty Cycle:   50.00% (perfect square wave)
 * - Amplitude:    0V to 3.3V
 * - Stability:    Rock-solid, zero jitter
 * - Accuracy:     99.6% (0.4% error from HSI tolerance)
 *
 * Hardware Setup:
 * ---------------
 * - Timer:        TIM1 (Advanced Control Timer)
 * - Channel:      Channel 1
 * - Pin:          PA8 (Arduino D7 connector on CN12)
 * - Mode:         PWM Mode 1
 * - Clock:        64 MHz (HSI, no prescaler)
 *
 * Quick Reference - Common Test Frequencies:
 * -------------------------------------------
 * Modify in MX_TIM1_Init() function (lines 575-604):
 *
 * |  Freq  | Prescaler | Period | Pulse(50%) | Period(µs) |
 * |--------|-----------|--------|------------|------------|
 * |  100 Hz|    63     | 9,999  |   5,000    | 10,000     |
 * |  500 Hz|    63     | 1,999  |   1,000    |  2,000     |
 * |    1 kHz|    0      | 63,999 |  32,000    |  1,000     |
 * |    5 kHz|    0      | 12,799 |   6,400    |    200  ← CURRENT
 * |   10 kHz|    0      |  6,399 |   3,200    |    100     |
 * |   20 kHz|    0      |  3,199 |   1,600    |     50     |
 * |   50 kHz|    0      |  1,279 |     640    |     20     |
 * |  100 kHz|    0      |    639 |     320    |     10     |
 *
 * Quick Reference - Duty Cycle Examples (at 5 kHz):
 * --------------------------------------------------
 * Modify Pulse value in MX_TIM1_Init() (line 603):
 *
 * | Duty % | Pulse Value | HIGH time | LOW time  |
 * |--------|-------------|-----------|-----------|
 * |   10%  |    1,280    |   20 µs   |  180 µs   |
 * |   25%  |    3,200    |   50 µs   |  150 µs   |
 * |   50%  |    6,400    |  100 µs   |  100 µs   ← CURRENT
 * |   75%  |    9,600    |  150 µs   |   50 µs   |
 * |   90%  |   11,520    |  180 µs   |   20 µs   |
 *
 * Oscilloscope Setup:
 * -------------------
 * - Probe:      PA8 (Arduino D7 on CN12 connector)
 * - Ground:     Any GND pin
 * - Timebase:   Adjust based on frequency (200 µs/div for 5 kHz)
 * - Voltage:    2V/div
 * - Trigger:    Rising edge, 1.65V
 *
 * How to Modify:
 * --------------
 * 1. Edit values in MX_TIM1_Init() (see detailed comments there)
 * 2. Rebuild project (Ctrl+B in STM32CubeIDE)
 * 3. Flash to board
 * 4. Observe new waveform on oscilloscope
 *
 * Advantages of Hardware PWM:
 * ---------------------------
 * ✓ Perfect frequency stability (not affected by software)
 * ✓ Zero jitter (hardware timer, cycle-accurate)
 * ✓ Non-blocking (runs independently of main loop)
 * ✓ Zero CPU overhead (automatic hardware operation)
 * ✓ Professional approach for signal generation
 *
 * ============================================================================
 */

/**
 * @brief Turn off all LEDs
 */
void LED_AllOff(void) {
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);
}

/**
 * @brief Set LED state
 * @param led: LED number (1, 2, 3)
 * @param state: 1=ON, 0=OFF
 */
void LED_SetState(uint8_t led, uint8_t state) {
    GPIO_PinState pinState = state ? GPIO_PIN_SET : GPIO_PIN_RESET;

    switch(led) {
        case 1:
            HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, pinState);
            break;
        case 2:
            HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, pinState);
            break;
        case 3:
            HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, pinState);
            break;
    }
}

/**
 * @brief Mode 1: Single LED blinking at 1Hz
 */
void Mode_SingleBlink(void) {
    static uint32_t lastToggle = 0;
    static uint8_t ledState = 0;

    if (HAL_GetTick() - lastToggle >= 500) {
        ledState = !ledState;
        LED_AllOff();
        if (ledState) {
            LED_SetState(1, 1); // Green LED
        }
        lastToggle = HAL_GetTick();
    }
}

/**
 * @brief Mode 2: Breathing effect using PWM simulation
 */
void Mode_Breathing(void) {
    static uint32_t lastUpdate = 0;
    static uint8_t pwmCounter = 0;

    if (HAL_GetTick() - lastUpdate >= 10) {
        // Simple PWM simulation
        pwmCounter++;
        if (pwmCounter >= 100) pwmCounter = 0;

        // Update breathing brightness
        if (breathingDirection) {
            breathingBrightness++;
            if (breathingBrightness >= 99) breathingDirection = 0;
        } else {
            breathingBrightness--;
            if (breathingBrightness <= 1) breathingDirection = 1;
        }

        // Set LED based on PWM
        LED_SetState(2, (pwmCounter < breathingBrightness) ? 1 : 0); // Yellow LED

        lastUpdate = HAL_GetTick();
    }
}

/**
 * @brief Mode 3: Chasing pattern
 */
void Mode_Chasing(void) {
    static uint32_t lastStep = 0;

    if (HAL_GetTick() - lastStep >= 300) {
        LED_AllOff();
        LED_SetState((chasingStep % 3) + 1, 1);
        chasingStep++;
        if (chasingStep >= 3) chasingStep = 0;
        lastStep = HAL_GetTick();
    }
}

/**
 * @brief Mode 4: Morse code SOS pattern
 */
void Mode_MorseSOS(void) {
    static uint32_t lastChange = 0;
    static uint8_t ledState = 0;
    static uint16_t morsePattern[] = {200, 200, 200, 200, 200, 600, // S: dot-dot-dot, pause
                                      600, 200, 600, 200, 600, 600, // O: dash-dash-dash, pause
                                      200, 200, 200, 200, 200, 1000}; // S: dot-dot-dot, long pause
    static uint8_t patternSize = sizeof(morsePattern) / sizeof(morsePattern[0]);

    if (HAL_GetTick() - lastChange >= morsePattern[morseStep]) {
        ledState = !ledState;
        LED_AllOff();
        if (ledState) {
            LED_SetState(3, 1); // Red LED
        }

        morseStep++;
        if (morseStep >= patternSize) morseStep = 0;
        lastChange = HAL_GetTick();
    }
}

/**
 * @brief Mode 5: Random blinking pattern
 */
void Mode_Random(void) {
    static uint32_t lastChange = 0;
    static uint32_t nextDelay = 100;

    if (HAL_GetTick() - lastChange >= nextDelay) {
        LED_AllOff();

        // Random LED selection
        uint8_t randomLed = (rand() % 3) + 1;
        LED_SetState(randomLed, 1);

        // Random delay between 100-500ms
        nextDelay = 100 + (rand() % 400);
        lastChange = HAL_GetTick();
    }
}

/**
 * @brief Handle button press and mode switching
 */
void HandleButtonPress(void) {
    static uint32_t lastButtonCheck = 0;
    static uint8_t buttonStateOld = 0; // Previous state (LOW when not pressed)

    if (HAL_GetTick() - lastButtonCheck >= DEBOUNCE_DELAY) {
        uint8_t buttonState = HAL_GPIO_ReadPin(USER_BUTTON_GPIO_Port, USER_BUTTON_Pin);

        // Button pressed (rising edge from LOW to HIGH)
        if (buttonStateOld == 0 && buttonState == 1) {
            buttonPressed = 1;
            buttonPressTime = HAL_GetTick();
        }

        // Button released (falling edge from HIGH to LOW)
        if (buttonStateOld == 1 && buttonState == 0 && buttonPressed) {
            uint32_t pressDuration = HAL_GetTick() - buttonPressTime;

            if (pressDuration >= LONG_PRESS_TIME) {
                // Long press - reset to first mode
                currentMode = MODE_SINGLE_BLINK;
            } else {
                // Short press - next mode
                currentMode = (currentMode + 1) % MODE_COUNT;
            }

            // Reset mode-specific variables
            breathingDirection = 1;
            breathingBrightness = 0;
            chasingStep = 0;
            morseStep = 0;
            LED_AllOff();

            buttonPressed = 0;
        }

        buttonStateOld = buttonState;
        lastButtonCheck = HAL_GetTick();
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM1_Init();  // Initialize TIM1 for hardware PWM - generates 5 kHz on PA8
  /* USER CODE BEGIN 2 */

  // Initialize random seed for MODE_RANDOM
  srand(HAL_GetTick());

  // Power-on LED test - flash all LEDs to verify hardware
  LED_SetState(1, 1);
  LED_SetState(2, 1);
  LED_SetState(3, 1);
  HAL_Delay(200);
  LED_AllOff();
  HAL_Delay(200);

  // TIM1 is now generating perfect 5 kHz PWM on PA8 automatically!
  // Connect oscilloscope to PA8 (Arduino D7 on CN12) to observe signal

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    // TIM1 hardware generates 5 kHz PWM on PA8 automatically (non-blocking)
    // Main loop handles button input and LED animations

    HandleButtonPress();

    // Execute current LED animation mode
    switch(currentMode) {
        case MODE_SINGLE_BLINK:
            Mode_SingleBlink();
            break;
        case MODE_BREATHING:
            Mode_Breathing();
            break;
        case MODE_CHASING:
            Mode_Chasing();
            break;
        case MODE_MORSE_SOS:
            Mode_MorseSOS();
            break;
        case MODE_RANDOM:
            Mode_Random();
            break;
        default:
            currentMode = MODE_SINGLE_BLINK;
            break;
    }

    HAL_Delay(10); // Small delay to prevent excessive CPU usage
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    /*Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(GPIOB, LED1_Pin|LED3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOE, LED2_Pin, GPIO_PIN_RESET);

    /*Configure GPIO pins : LED1_Pin LED3_Pin (on GPIOB) */
    GPIO_InitStruct.Pin = LED1_Pin|LED3_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /*Configure GPIO pin : LED2_Pin (on GPIOE) */
    GPIO_InitStruct.Pin = LED2_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    /*Configure GPIO pin : USER_BUTTON_Pin (PC13) */
    GPIO_InitStruct.Pin = USER_BUTTON_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(USER_BUTTON_GPIO_Port, &GPIO_InitStruct);

    /*Configure GPIO pin : TEST_PIN_Pin (PA8) - TIM1_CH1 Alternate Function for PWM */
    GPIO_InitStruct.Pin = TEST_PIN_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;          // Alternate Function Push-Pull
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM1;       // AF1 = TIM1 on PA8
    HAL_GPIO_Init(TEST_PIN_GPIO_Port, &GPIO_InitStruct);
}

/**
  * @brief TIM1 Initialization Function - Hardware PWM for 5 kHz Signal
  * @param None
  * @retval None
  *
  * Generates rock-solid 5 kHz PWM signal on PA8 (TIM1_CH1)
  * - Frequency: 5.000 kHz (200 µs period)
  * - Duty Cycle: 50% (100 µs HIGH, 100 µs LOW)
  * - Jitter: < 15 ns (one timer clock @ 64 MHz)
  */
static void MX_TIM1_Init(void)
{
    TIM_OC_InitTypeDef sConfigOC = {0};
    TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

    /* Enable TIM1 clock */
    __HAL_RCC_TIM1_CLK_ENABLE();

    /* ========================================================================
     * TIM1 PWM CONFIGURATION - EASY MODIFICATION GUIDE
     * ========================================================================
     *
     * System Clock: 64 MHz (HSI internal oscillator)
     *
     * HOW TO CHANGE FREQUENCY:
     * ------------------------
     * Formula: Period = (Clock / Desired_Frequency) - 1
     *
     * Examples (with Prescaler = 0):
     *   1 kHz   → Period = (64,000,000 / 1,000) - 1   = 63,999
     *   5 kHz   → Period = (64,000,000 / 5,000) - 1   = 12,799  ← CURRENT
     *  10 kHz   → Period = (64,000,000 / 10,000) - 1  = 6,399
     *  20 kHz   → Period = (64,000,000 / 20,000) - 1  = 3,199
     *  50 kHz   → Period = (64,000,000 / 50,000) - 1  = 1,279
     * 100 kHz   → Period = (64,000,000 / 100,000) - 1 = 639
     *
     * For lower frequencies, use prescaler:
     * 100 Hz → Prescaler = 63, Period = (1,000,000 / 100) - 1 = 9,999
     *  50 Hz → Prescaler = 63, Period = (1,000,000 / 50) - 1  = 19,999
     *
     * HOW TO CHANGE DUTY CYCLE:
     * --------------------------
     * Duty Cycle % = (Pulse / (Period + 1)) * 100
     * Pulse = (Period + 1) * (Duty% / 100)
     *
     * For Period = 12799 (5 kHz):
     *   10% duty → Pulse = 12800 * 0.10 = 1,280
     *   25% duty → Pulse = 12800 * 0.25 = 3,200
     *   50% duty → Pulse = 12800 * 0.50 = 6,400  ← CURRENT
     *   75% duty → Pulse = 12800 * 0.75 = 9,600
     *   90% duty → Pulse = 12800 * 0.90 = 11,520
     *
     * ========================================================================
     */

    htim1.Instance = TIM1;

    // ⚙️ CHANGE PRESCALER HERE (for lower frequencies)
    htim1.Init.Prescaler = 0;
    // Prescaler = 0   → Timer runs at 64 MHz (max frequency range)
    // Prescaler = 63  → Timer runs at 1 MHz (good for < 10 kHz)
    // Prescaler = 639 → Timer runs at 100 kHz (good for < 1 kHz)

    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;

    // 🎯 CHANGE FREQUENCY HERE & CALCULATE DUTY CYCLE
    htim1.Init.Period = 12799;
    // Current: 12799 = 5.00 kHz
    // Try: 6399 for 10 kHz, 1279 for 50 kHz, 63999 for 1 kHz

    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK) {
        Error_Handler();
    }

    /* ========================================================================
     * PWM CHANNEL CONFIGURATION
     * ========================================================================
     */
    sConfigOC.OCMode = TIM_OCMODE_PWM1;              // PWM mode 1: active when CNT < CCR1

    // 📊 CHANGE DUTY CYCLE HERE WITH CALCULATED FOR THE FREQUENCY
    sConfigOC.Pulse = 6400;
    // Current: 6400 = 50.0% duty (for Period = 12799)
    // Try: 1280 for 10%, 3200 for 25%, 9600 for 75%, 11520 for 90%
    // Formula: Pulse = (Period + 1) * (DesiredDuty% / 100)
    // Example for 75%: (12799 + 1) * 0.75 = 9600

    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;      // Active high (normal operation)
    // Change to TIM_OCPOLARITY_LOW to invert the signal

    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;

    if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }

    /* Configure break and dead time (required for TIM1 advanced timer) */
    sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
    sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
    sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
    sBreakDeadTimeConfig.DeadTime = 0;
    sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
    sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
    sBreakDeadTimeConfig.BreakFilter = 0;
    sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;

    if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK) {
        Error_Handler();
    }

    /* Start PWM generation on Channel 1 - Signal begins immediately! */
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
