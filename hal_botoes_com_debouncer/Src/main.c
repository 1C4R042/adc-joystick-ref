/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Este projeto é uma versão HAL do projeto botoes_com_debouncer (na CMSIS)
  * @date			: 1/2/2026
  * @author			: Wu Shin-Ting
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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/**
 * @brief Tempo de debounce (em milissegundos) para filtragem do botão.
 */
#define DEBOUNCE_MS  20

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
 * @brief Lê um botão com debounce (botões ativos em nível baixo)
 * @param GPIOx  Porta GPIO
 * @param GPIO_Pin Pino
 * @return 1 se pressionado, 0 caso contrário
 */
static uint8_t ButtonPressed(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET) // ativo baixo
    {
        HAL_Delay(DEBOUNCE_MS);

        // confirma após debounce
        if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET)
            return 1;
    }
    return 0;
}

/**
 * @brief Desliga todos os LEDs RGB.
 * @details Força os pinos LED_R, LED_B e LED_G para nível lógico baixo
 *          (GPIO_PIN_RESET), garantindo que nenhum LED permaneça aceso.
 *
 * @note Pressupõe que os LEDs estejam conectados de forma ativa em nível alto
 *       (GPIO_PIN_SET = ligado).
 */
static void AllLedsOff(void)
{
    HAL_GPIO_WritePin(GPIOA, LED_R_Pin | LED_B_Pin | LED_G_Pin, GPIO_PIN_RESET);
}

/**
 * @brief Liga somente um LED do conjunto RGB.
 * @param[in] led_pin Pino do LED a ser ligado (ex.: LED_R_Pin, LED_B_Pin ou LED_G_Pin).
 * @details Desliga todos os LEDs e em seguida liga apenas o LED indicado por
 *          @p led_pin, garantindo que apenas um LED permaneça ligado por vez.
 *
 * @note O pino informado deve pertencer ao mesmo GPIO (GPIOA) utilizado pelos LEDs.
 */
static void SetLedOnly(uint16_t led_pin)
{
    // Desliga todos e liga apenas o desejado
    AllLedsOff();
    HAL_GPIO_WritePin(GPIOA, led_pin, GPIO_PIN_SET);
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
  /* USER CODE BEGIN 2 */
  AllLedsOff();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
      // Botão A (PB12) → LED_R (PA2)
      if (ButtonPressed(Botao_A_GPIO_Port, Botao_A_Pin))
      {
          SetLedOnly(LED_R_Pin);
      }
      // Botão B (PA15) → LED_B (PA5)
      else if (ButtonPressed(Botao_B_GPIO_Port, Botao_B_Pin))
      {
          SetLedOnly(LED_B_Pin);
      }
      // Botão C (PB5) → LED_G (PA7)
      else if (ButtonPressed(Botao_C_GPIO_Port, Botao_C_Pin))
      {
          SetLedOnly(LED_G_Pin);
      }
      // Nenhum botão pressionado
      else
      {
          AllLedsOff();
      }

      // Pequeno delay para reduzir polling agressivo
      HAL_Delay(1);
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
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
