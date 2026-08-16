/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ALCD.h"
#include "uart_buffer.h"
#include "string.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
  uint16_t frequency;
  uint16_t duration;
} Note;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ACD_MAX_SAMPLES             512
#define BUTTON_DEBOUNCE_MS          50

#define JS_X_LOW                    200   // DOWN
#define JS_X_ZONE_START             1900  // DEADZONE
#define JS_X_ZONE_END               2100  // DEADZONE
#define JS_X_HIGH                   3900  // UP

#define JS_Y_LOW                    200   // RIGHT
#define JS_Y_ZONE_START             1900  // DEADZONE
#define JS_Y_ZONE_END               2100  // DEADZONE
#define JS_Y_HIGH                   3900  // LEFT

#define Z                           400
#define Z_2                         200
#define Z_3_2                       600

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint16_t LEDState = 1000;
static uint16_t HeartBeat = 0;
static uint8_t buttonPressed = 0;

static uint8_t MenuIndex = 0;
static uint8_t InMenu = 1;
static uint8_t JoystickReady = 0;

static uint32_t adcValueX = 0;
static uint32_t adcValueY = 0;

static uint16_t adcX = 0;
static uint16_t adcY = 0;

static uint16_t adcSampleCountX = 0;
static uint16_t adcSampleCountY = 0;

static const Note NokiaMelody[] = {
  {1319, Z_2},    // E6
  {1175, Z_2},    // D6
  {740, Z},       // F#5
  {831, Z},       // G#5
  {1109, Z_2},    // C#6
  {988, Z_2},     // B5
  {587, Z},       // D5
  {659, Z},       // E5
  {988, Z_2},     // B5
  {880, Z_2},     // A5
  {554, Z},       // C#5
  {659, Z},       // E5
  {880, Z_3_2}    // A5
};

static uint8_t uart1RxBuf[100];
static UART_CircularBuffer uart1Rx;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void TerminalLoop();
void JoystickLoop();
void MelodyLoop();
void DimmerLoop();

void MenuLoop();

void DrawJoystickBar(uint8_t row, uint16_t value, uint16_t low, uint16_t zoneStart, uint16_t zoneEnd, uint16_t high);

void BuzzerSetFrequency(uint16_t frequency);
void BuzzerStop();

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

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
  MX_DMA_Init();
  MX_TIM1_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_TIM10_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  ALCD_init(16, 2);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, LEDState);
  HAL_TIM_Base_Start_IT(&htim1);
  HAL_ADC_Start_IT(&hadc1);
  HAL_ADC_Start_IT(&hadc2);

  UART_CircularBuffer_init( &uart1Rx, &huart1, uart1RxBuf, sizeof(uart1RxBuf));
  UART_CircularBuffer_receive(&uart1Rx);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (buttonPressed) {
    buttonPressed = 0;
    InMenu = !InMenu;
    }
    
    if (InMenu) {
      if (JoystickReady) {
        
        if (adcX > JS_X_HIGH) { // UP
          if (MenuIndex >= 2)
            MenuIndex -= 2;

          JoystickReady = 0;
        }
        else if (adcX < JS_X_LOW) { // DOWN
          if (MenuIndex <= 1)
            MenuIndex += 2;

          JoystickReady = 0;
        }
        else if (adcY > JS_Y_HIGH) { // LEFT
          if (MenuIndex == 1)
            MenuIndex = 0;
          else if (MenuIndex == 3)
            MenuIndex = 2;

          JoystickReady = 0;
        }
        else if (adcY < JS_Y_LOW) { // RIGHT
          if (MenuIndex == 0)
            MenuIndex = 1;
          else if (MenuIndex == 2)
            MenuIndex = 3;

          JoystickReady = 0;
        }
      }
      // Joystick returned to center
      if (adcX >= JS_X_ZONE_START &&
          adcX <= JS_X_ZONE_END &&
          adcY >= JS_Y_ZONE_START &&
          adcY <= JS_Y_ZONE_END) {
        JoystickReady = 1;
      }
      MenuLoop();
    }
    else {
      switch (MenuIndex) {
        case 0:
          ALCD_clear();
          TerminalLoop();
          break;
        case 1:
          ALCD_clear();
          MelodyLoop();
          break;
        case 2:
          ALCD_clear();
          JoystickLoop();
          break;
        case 3:
          ALCD_clear();
          DimmerLoop();
          break;
        default:
          break;
      }
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

// Joystick ADC 
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
  if (hadc->Instance == ADC1) {
    adcValueX += HAL_ADC_GetValue(hadc); 

    if (++adcSampleCountX >= ACD_MAX_SAMPLES) {
      adcX = adcValueX / ACD_MAX_SAMPLES;
      adcValueX = 0;
      adcSampleCountX = 0;
    }
    HAL_ADC_Start_IT(hadc);
  }
  else if (hadc->Instance == ADC2) {
    adcValueY += HAL_ADC_GetValue(hadc);

    if (++adcSampleCountY >= ACD_MAX_SAMPLES) {
      adcY = adcValueY / ACD_MAX_SAMPLES;
      adcValueY = 0;
      adcSampleCountY = 0;
    }
    HAL_ADC_Start_IT(hadc);
  }
}
// Button
void HAL_GPIO_EXTI_Callback(uint16_t pin) {
  static uint32_t last = 0;
  if (pin == BTN_Pin) {
    uint32_t now = HAL_GetTick();

    if ((now - last) >= BUTTON_DEBOUNCE_MS){
      last = now;
      buttonPressed = 1;
    }
  }
}
// HeartBeat
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == TIM1) {
    HeartBeat++;
    if (HeartBeat >= 500) {
      HeartBeat = 0;
      HAL_GPIO_TogglePin(HB_GPIO_Port, HB_Pin);
    }
  } 
}

void TerminalLoop() {
  char line[33];
  ALCD_printfXY(0, 0, "Terminal:");
  while (1) {
    if (UART_CircularBuffer_available(&uart1Rx) > 0) {
      int16_t len = UART_CircularBuffer_findByte(&uart1Rx, '\n');

      if (len >= 0) {
        len++;   // For '\n'

        if (len > 32) {
          len = 32;
        }
        UART_CircularBuffer_readBytes(&uart1Rx, (uint8_t *)line, len);
        // For CR/LF
        for (int i = 0; i < len; i++) {
          if (line[i] == '\r' || line[i] == '\n') {
            line[i] = '\0';
            break;
          }
        }
        // Display
        ALCD_printfXY(0, 1, "%-16.16s", line);
        if (strlen(line) > 16) {
          ALCD_printfXY(0, 1, "%-16.16s", &line[16]);
        }
      }
    }

    if (buttonPressed) {
      buttonPressed = 0;
      InMenu = 1;
      break;
    }
  }
}
void JoystickLoop() {
  while (1) {
    DrawJoystickBar(0, adcX,
                       JS_X_LOW,
                       JS_X_ZONE_START,
                       JS_X_ZONE_END,
                       JS_X_HIGH);

    DrawJoystickBar(1, adcY,
                       JS_Y_LOW,
                       JS_Y_ZONE_START,
                       JS_Y_ZONE_END,
                       JS_Y_HIGH);

    if (buttonPressed) {
    buttonPressed = 0;
    InMenu = !InMenu;
    break;
    }
  }
}
void MelodyLoop() {
  uint32_t melodyLength = sizeof(NokiaMelody) / sizeof(NokiaMelody[0]);
  uint32_t noteIndex = 0;

  HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1);
  BuzzerStop();

  while (1) {
    if (buttonPressed) {
      buttonPressed = 0;
      BuzzerStop(); // For stoping buzzer in the menu
      InMenu = 1;
      break;
    }
    // Display
    ALCD_printfXY(0, 0, "Melody:");
    ALCD_printfXY(0, 1, "Nokia Tone");
    // Play note
    BuzzerSetFrequency(NokiaMelody[noteIndex].frequency);

    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < NokiaMelody[noteIndex].duration) {
      if (buttonPressed) {
        buttonPressed = 0;
        BuzzerStop(); // For stoping buzzer mid playing
        InMenu = 1;
        return;
      }
    }
    BuzzerStop();
    // Next note
    noteIndex++;
    if (noteIndex >= melodyLength) {
      noteIndex = 0;
    }
  }
}
void DimmerLoop() {
  while (1) {
    static uint32_t LastUpdate = 0;
    ALCD_printfXY(5, 0, "PWM:%-3u", LEDState / 10);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, LEDState);

    if (HAL_GetTick() - LastUpdate >= 5) {
      LastUpdate = HAL_GetTick();
      if (adcX > JS_X_HIGH) {
        if (LEDState < 1000)
          LEDState++;
      }
      else if (adcX < JS_X_LOW) {
        if (LEDState > 0)
          LEDState--;
      }
    }
    if (buttonPressed) {
    buttonPressed = 0;
    InMenu = !InMenu;
    break;
    }
  }
}

void MenuLoop() {
  switch(MenuIndex) {
    case 0:
      ALCD_printfXY(0, 0, ">Terminal Melody Joystick Dimmer");
      break;
    case 1:
      ALCD_printfXY(0, 0, " Terminal>Melody Joystick Dimmer");
      break;
    case 2:
      ALCD_printfXY(0, 0, " Terminal Melody>Joystick Dimmer");
      break;
    case 3:
      ALCD_printfXY(0, 0, " Terminal Melody Joystick>Dimmer");
      break;
    default:
    break;
  }
}

void DrawJoystickBar(uint8_t row, uint16_t value, uint16_t low, uint16_t zoneStart, uint16_t zoneEnd, uint16_t high) {
  uint8_t length;
  char bar[17];

  if (value <= low) {
    length = 0; // Empty
  }
  else if (value < zoneStart) { // 0 to 8
    length = (uint8_t)(((uint32_t)(value - low) * 8) / (zoneStart - low)); 
  }
  else if (value <= zoneEnd) { // Dead Zone
    length = 8; 
  }
  else if (value < high) { // 8 to 16
    length = 8 + (uint8_t)(((uint32_t)(value - zoneEnd) * 8) / (high - zoneEnd)); 
  }
  else { // Full
    length = 16;
  }

  for (uint8_t i = 0; i < 16; i++) {
    bar[i] = (i < length) ? '#' : ' ';
  }

  bar[16] = '\0';
  ALCD_printfXY(0, row, "%s", bar);
}

void BuzzerSetFrequency(uint16_t frequency) {
  if (frequency == 0) {
    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 0);
    return;
  }

  uint32_t arr;
  arr = (1000000UL / frequency) - 1;

  __HAL_TIM_SET_AUTORELOAD(&htim10, arr);
  __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, (arr + 1) / 2);
  __HAL_TIM_SET_COUNTER(&htim10, 0);
}
void BuzzerStop() {
  __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 0);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
  switch ((uint32_t) huart->Instance) {
    case USART1_BASE:
      UART_CircularBuffer_handleRx(&uart1Rx);
      break;
    default:
      break;
  }
}

/* USER CODE END 4 */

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
#ifdef USE_FULL_ASSERT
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
