/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @author         : Pedro Henrique Guerra
  * @date		    : 20/1/2026
  * @brief          : Leitura de joystick analógico via ADC e visualização via UART
  *
  * @details
  * Este firmware realiza a leitura de dois eixos analógicos de um joystick
  * utilizando o conversor analógico-digital (ADC) do microcontrolador STM32.
  *
  * Os dois canais do joystick são amostrados alternadamente através de uma
  * interrupção de conversão do ADC. Após cada conversão, o firmware altera
  * dinamicamente o canal do ADC para capturar o próximo eixo.
  *
  * Os valores lidos são convertidos em uma representação visual utilizando
  * barras ASCII transmitidas pela interface UART.
  *
  * Fluxo do sistema:
  *
  * 1. Inicialização do HAL
  * 2. Configuração do clock do sistema
  * 3. Inicialização do ADC e da UART
  * 4. Conversões ADC contínuas via interrupção
  * 5. Atualização das posições X e Y do joystick
  * 6. Geração de barras ASCII
  * 7. Transmissão pela UART
  *
  * Estrutura da barra exibida:
  *
  * X: [        o                     ]  Y: [              o           ]
  *
  * onde 'o' representa a posição atual do eixo.
  *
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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/**
 * @def BAR_WIDTH
 * @brief Largura da barra ASCII utilizada para representar o valor do joystick.
 *
 * Define o número de posições possíveis exibidas para cada eixo.
 */
#define BAR_WIDTH   40
/**
 * @def ADC_MAX
 * @brief Valor máximo do conversor ADC de 12 bits.
 *
 * Usado para normalizar o valor lido e mapear para a posição da barra.
 */
#define ADC_MAX     4095 /**< Valor máximo do ADC (12 bits) */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/**
 * @brief Handle do ADC1 utilizado para leitura do joystick.
 */
extern ADC_HandleTypeDef hadc1;
/**
 * @brief Handle da UART1 utilizada para transmissão serial.
 */
extern UART_HandleTypeDef huart1;
/**
 * @brief Valor bruto do eixo X do joystick.
 *
 * Atualizado dentro da interrupção de conversão do ADC.
 */
volatile uint16_t adc_x_raw;
/**
 * @brief Valor bruto do eixo Y do joystick.
 *
 * Atualizado dentro da interrupção de conversão do ADC.
 */
volatile uint16_t adc_y_raw;
/**
 * @brief Canal ADC atualmente configurado.
 *
 * Utilizado para alternar dinamicamente entre os canais
 * correspondentes aos eixos X e Y do joystick.
 */
volatile uint8_t  adc_channel = ADC_CHANNEL_9;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc);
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

  /* Configure the system clockk */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  /* Canal inicial */

  HAL_ADC_Start_IT(&hadc1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
	  uint8_t bar_x_pos = (adc_x_raw * BAR_WIDTH) / ADC_MAX;
	  uint8_t bar_y_pos = (adc_y_raw * BAR_WIDTH) / ADC_MAX;

		  char buffer[120];
		  char *ptr = buffer;

		  ptr += sprintf(ptr, "\rX: [");
		  for (uint8_t i = 0; i < BAR_WIDTH; i++)
		      ptr += sprintf(ptr, (i == bar_x_pos) ? "o" : " ");

		  ptr += sprintf(ptr, "]  Y: [");
		  for (uint8_t i = 0; i < BAR_WIDTH; i++)
		       ptr += sprintf(ptr, (i == bar_y_pos) ? "o" : " ");

		  sprintf(ptr, "]");

		  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);

		  HAL_Delay(50);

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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/**
 * @brief Callback executado quando uma conversão ADC é finalizada.
 *
 * @param hadc Ponteiro para a estrutura do ADC que gerou a interrupção.
 *
 * @details
 * Esta função alterna entre dois canais ADC para capturar os dois eixos
 * do joystick.
 *
 * Funcionamento:
 *
 * - Se o canal atual for X:
 *      - salva valor em adc_x_raw
 *      - configura canal Y
 *
 * - Se o canal atual for Y:
 *      - salva valor em adc_y_raw
 *      - configura canal X
 *
 * Após a reconfiguração do canal, uma nova conversão é iniciada
 * automaticamente em modo de interrupção.
 */

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    uint16_t value = HAL_ADC_GetValue(hadc);

    ADC_ChannelConfTypeDef sConfig = {0};

    if (adc_channel == ADC_CHANNEL_9)
    {
        adc_x_raw = value;

        sConfig.Channel = ADC_CHANNEL_6;
        adc_channel = ADC_CHANNEL_6;
    }
    else
    {
        adc_y_raw = value;

        sConfig.Channel = ADC_CHANNEL_9;
        adc_channel = ADC_CHANNEL_9;
    }

    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_112CYCLES;

    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
    HAL_ADC_Start_IT(&hadc1);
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
