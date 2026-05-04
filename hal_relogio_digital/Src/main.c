/* USER CODE BEGIN Header */
/**
  * @file main.c
  * @brief Exibição de relógio em display OLED SSD1306 usando RTC do STM32.
  *
  * @details
  * Este programa utiliza o periférico RTC do microcontrolador STM32 para
  * manter a contagem de tempo e exibir a hora atual em um display OLED
  * SSD1306 (128x64) conectado via I2C.
  *
  * O fluxo principal consiste em:
  * - Inicialização do HAL
  * - Configuração do clock do sistema
  * - Inicialização dos periféricos GPIO, I2C3 e RTC
  * - Inicialização do display OLED conectado nos pinos PA8 (SCL) e PB8 (SDA)
  * - Leitura periódica do horário do RTC
  * - Exibição da hora formatada no display
  *
  * O sistema utiliza duas fontes externas de clock:
  *
  * - **HSE (High Speed External)** – 16 MHz
  *   Utilizado como clock principal do sistema e periféricos.
  *
  * - **LSE (Low Speed External)** – 32.768 kHz
  *   Utilizado como fonte de clock para o periférico RTC.
  *
  * A função `SystemClock_Config()` habilita essas fontes através das
  * funções HAL de configuração do RCC.
  *
  * A leitura do horário é feita continuamente com:
  *
  * @code
  * HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
  * HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
  * @endcode
  *
  * A chamada de `HAL_RTC_GetDate()` após `HAL_RTC_GetTime()` é necessária
  * para liberar os registradores internos do RTC.
  *
  * O display OLED é controlado através da biblioteca externa
  * **libhal_BDL_Library.a**, utilizando comunicação I2C configurada pelo CubeMX.
  *
  * @attention: Para utilizar as funções do SSD1306 é necessário configurar o projeto
  * no STM32CubeIDE.
  *
  * ### Include paths
  * Properties → C/C++ Build → Settings
  *
  * #### MCU/MPU GCC Compiler → Include paths
  *   + Adicionar os diretórios contendo: `ssd1306*.h` e `conversions.h`
  *
  * ### Linker
  * #### MCU/MPU GCC Linker → Libraries
  *	 + Adicionar:  hal_BDL_Library
  * ####  → Library search path
  *	 + Adicionar:  o diretório contendo libhal_BDL_Library.a
  *
  *	 @author: Wu Shin - Ting
  *	 @date: 5/03/2026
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
#include "i2c.h"
#include "rtc.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "conversions.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t gHours;
uint8_t gMinutes;
uint8_t gSeconds;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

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
	char time_str[9]; /* "HH:MM:SS" */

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
  MX_I2C3_Init();
  MX_RTC_Init();
  /* USER CODE BEGIN 2 */
	/* ----------------------------------------------------------------
	 * Inicialização
	 * ---------------------------------------------------------------- */
	/* Inicializa o display SSD1306 */
	ssd1306_Init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	/* Configurar o tempo inicial */
	RTC_TimeTypeDef sTime = {0};
	RTC_DateTypeDef sDate = {0}; // Necessário para a leitura correta no F4

	/* Definir o tempo inicial: 17:58:55 */
	sTime.Hours = 17;
	sTime.Minutes = 58;
	sTime.Seconds = 55;
	sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
	sTime.StoreOperation = RTC_STOREOPERATION_RESET;

	if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
	{
		Error_Handler();
	}

	while (1)
	{
		/*Obter o tempo e data correntes  */
		HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN); // Important: Must call GetDate after GetTime

		/* Formatar os valores em HH:MM:SS  */
		format_time_hhmmss(sTime.Hours, sTime.Minutes, sTime.Seconds, time_str);

		gHours = sTime.Hours;
		gMinutes = sTime.Minutes;
		gSeconds = sTime.Seconds;

		/* Preecher a tela com a cor branca */
		ssd1306_Fill(White);

		/* Centralizar text (128x64) */
		ssd1306_SetCursor(32, 24);

		/* Escrever o texto em fonte 7x10 e cor preta */
		ssd1306_WriteString(time_str, Font_7x10, Black);

		/* Atualizar a tela */
		ssd1306_UpdateScreen();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 128;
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
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV4;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
