/* USER CODE BEGIN Header */
/**
  * @file main.c
  * @brief Exemplo de controle de LEDs WS2812 (NeoPixel) utilizando SPI5 + DMA2 com HAL.
  *
  * @details
  * Este projeto é uma implementação baseada em HAL do exemplo CMSIS
  * **neopixel_mosi**, sendo também uma variante do projeto **hal_neopixel_V1A**.
  *
  * O objetivo é demonstrar o controle de uma cadeia de LEDs WS2812 utilizando
  * o periférico **SPI5** em conjunto com **DMA2**, permitindo a transmissão do
  * fluxo de dados necessário para os LEDs com mínima intervenção da CPU.
  *
  * As funcionalidades foram estruturadas em dois módulos principais:
  *
  * ### 1. Drivers de comunicação (`ws2812_spi`)
  * Este módulo é responsável pela comunicação de baixo nível com a cadeia
  * de LEDs, incluindo:
  * - configuração do periférico SPI5
  * - configuração e uso do DMA2
  * - transmissão do fluxo de bits codificado para o protocolo WS2812
  *
  * ### 2. Operações sobre as cores dos LEDs (`ws2812_color`)
  * Este módulo realiza as operações de alto nível sobre os LEDs, tais como:
  * - manipulação de pixels individuais
  * - preenchimento de cores
  * - geração de gradientes
  * - controle de brilho
  * - preparação do buffer lógico de LEDs
  *
  * Dessa forma, a lógica de manipulação de cores fica **independente do
  * protocolo físico de transmissão**, permitindo reutilização entre diferentes
  * implementações de driver (PWM ou SPI). Este módulo é **compartilhado com o
  * projeto `hal_neopixel_V1A`**, que implementa o controle de WS2812 utilizando
  * **TIM1 PWM + DMA2**. As funções comuns estão na biblioteca estática
  * hal_BDL_Library.a. Para utilizar suas funções na construção de um código
  * executável, é necessário configurar o projeto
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
  * A combinação **TIM1 PWM + DMA2** possui várias funções e macros já
  * implementadas na HAL para geração de formas de onda com suporte a DMA.
  *
  * Já a combinação **SPI5 + DMA2** possui **menos suporte direto na HAL**
  * para o controle da transmissão via DMA.
  *
  * Por esse motivo, em alguns pontos do driver `ws2812_spi` foi necessário
  * manipular diretamente bits de registradores utilizando as macros: `SET_BIT()` e
  * `CLEAR_BIT()`
  *
  * Essas macros permitem habilitar ou desabilitar funcionalidades do
  * periférico SPI e do controlador DMA quando não há funções HAL
  * equivalentes disponíveis.
  *
  * O exemplo executa as seguintes operações:
  *
  * 1. Inicialização do sistema HAL.
  * 2. Configuração do clock do sistema.
  * 3. Inicialização dos periféricos (GPIO, DMA e SPI).
  * 4. Inicialização do módulo de cores (`ws2812_color`).
  * 5. Inicialização do driver SPI (`ws2812_spi`).
  *
  * Em seguida são demonstradas algumas operações sobre os LEDs:
  * - ajuste de brilho
  * - preenchimento de todos os LEDs com uma cor
  * - geração de gradiente de cores
  * - configuração de pixels individuais
  * - animação simples alternando cores
  *
  * A atualização dos LEDs ocorre através da função: `ws2812_spi_show()`
  * que dispara a transmissão do buffer de dados via **SPI + DMA**.
  *
  * Hardware utilizado:
  * - Microcontrolador STM32 (HAL)
  * - SPI5
  * - DMA2
  * - LEDs WS2812 / NeoPixel
  *
  * @author Wu Shin Ting
  * @date   97/03/2026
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
#include "dma.h"
#include "spi.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ws2812_spi.h"
#include "ws2812_color.h"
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
  MX_SPI5_Init();
  /* USER CODE BEGIN 2 */
  ws2812_color_init(25);
//  ws2812_spi_init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  ws2812_set_brightness(50);   /* intensidade da cor */

  ws2812_fill_slots ();     /* preencher os slots que marcam fim da cadeia de LEDs */

  ws2812_fill(255, 50, 0);  /* preencher o buffer dos LEDs com "orange" */

  ws2812_spi_show();			  /* mostrar nos LEDs */

  HAL_Delay (100);            /* tempo de espera */

  /* setar no buffer o gradiente linear aritmético entre verde (LED 3) a azul (LED 13) */
  ws2812_set_pixel_line_gradient(3, 13, 0, 255, 0, 0, 0, 255);

  ws2812_spi_show();   /* mostra nos LEDs */

  HAL_Delay (100);            /* tempo de espera */

  ws2812_set_pixel_line(14, 16, 255, 0, 0); /* setar no buffer a cor vermelha do LED 14 a 16 */

  ws2812_spi_show();

  HAL_Delay (100);            /* tempo de espera */

  ws2812_set_pixel(20, 255, 255, 255);

  ws2812_spi_show();

  HAL_Delay (100);            /* tempo de espera */

  uint8_t toggle = 0;

  while (1)
  {
	  /* Laço de espera de baixo consumo */
      if (toggle)
      {
          ws2812_set_pixel(0, 255, 100, 0); /* yellow */
          ws2812_set_pixel(1, 255, 0, 0);   /* red */
      }
      else
      {
          ws2812_set_pixel(0, 255, 0, 0);
          ws2812_set_pixel(1, 255, 100, 0);
      }
      toggle ^= 1;

      ws2812_spi_show();

      HAL_Delay (100);            /* tempo de espera */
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
