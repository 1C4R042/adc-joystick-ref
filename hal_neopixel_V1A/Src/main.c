/* USER CODE BEGIN Header */
/**
  * @file main.c
  * @brief Exemplo de controle de LEDs NeoPixel (WS2812) usando HAL, TIM1 PWM e DMA.
  *
  * @details
  * Esta aplicação demonstra uma implementação baseada na biblioteca HAL do STM32
  * derivada da versão original **neopixel_V1A**, escrita em CMSIS.
  *
  * O objetivo desta versão é mostrar como configurar por meio de CubeMX os periféricos de hardware
  * do microcontrolador para gerar o protocolo WS2812 de forma totalmente
  * automática, sem intervenção da CPU durante a transmissão.
  *
  * ## Arquitetura utilizada
  * - **TIM1** configurado como gerador de PWM
  * - **Canal 3 do TIM1 (CCR3)** utilizado para modulação do sinal
  * - **DMA** realiza transferência direta de memória para o registrador CCR3
  * - **GPIO PA10** é usado como saída física para o barramento NeoPixel
  *
  * ## Funcionamento
  *
  * 1. Os dados de cor dos LEDs são convertidos para uma sequência de
  *    valores PWM e armazenados em um buffer na memória (dma_buffer).
  * 2. O **DMA** transfere automaticamente esses valores para o registrador
  *    **TIM1->CCR3**.
  * 3. O **timer gera o sinal PWM correspondente ao protocolo WS2812**.
  * 4. O sinal é transmitido diretamente para os LEDs NeoPixel através do pino **PA10**.
  *
  * Durante a transmissão:
  * - Nenhuma intervenção da CPU é necessária
  * - O hardware (TIM + DMA) gera todo o protocolo
  *
  * ## Vantagens da abordagem
  * - Baixo uso de CPU
  * - Temporização extremamente precisa
  * - Permite controle de cadeias longas de LEDs
  * - Alta confiabilidade do protocolo WS2812
  *
  * ## Fluxo do sinal
  *
  * @code
  * pixel_buffer
  *      │
  *      ▼
  * dma_buffer (slots WS2812)
  *      │
  *      ▼
  *     DMA  ─────► TIM1->CCR3
  *                 │
  *                 ▼
  *             PWM Output
  *                 │
  *                 ▼
  *                PA10
  *                 │
  *                 ▼
  *             NeoPixel chain
  * @endcode
  *
  * ## Demonstrações realizadas neste exemplo
  * - Preenchimento de LEDs com cor fixa
  * - Gradiente linear entre LEDs
  * - Controle individual de pixels
  * - Alternância periódica de cores
  *
  * @attention Dependência de biblioteca estática
  *
  * Para promover o reuso de código e manter a modularidade do projeto,
  * o executável desta aplicação depende de funções WS2812 (NeoPixel) que estão
  * implementadas na biblioteca estática **hal_BDL_Library.a**.
  *
  * Dessa forma, durante o processo de compilação e linkagem é necessário
  * informar ao ambiente de build tanto o caminho para os arquivos de
  * cabeçalho (*.h), que contêm os protótipos das funções utilizadas,
  * quanto o caminho da própria biblioteca estática.
  *
  * Sem essa configuração o projeto pode apresentar erros como:
  * - funções não declaradas (missing prototypes)
  * - símbolos indefinidos durante a etapa de linkagem (undefined reference)
  *
  * ## Configuração no STM32CubeIDE
  *
  * Abra o menu:
  * Project → Properties → C/C++ Build → Settings
  *
  * Em seguida configure:
  *
  * ### Inclusão dos arquivos de cabeçalho
  *
  * Adicionar o diretório que contém os arquivos *.h da biblioteca em:
  *
  * MPU/MCU GCC Compiler → Include Paths
  *
  * ### Inclusão da biblioteca estática
  *
  * Adicionar o caminho da biblioteca e seu nome em:
  *
  * MPU/MCU GCC Linker → Libraries
  *
  * Normalmente são necessários dois parâmetros:
  *
  * - **Library search path (-L)**: diretório onde está localizada a biblioteca
  * - **Library name (-l)**: nome da biblioteca sem o prefixo "lib" e sem a extensão ".a"
  *
  * Exemplo:
  * Biblioteca: libhal_BDL_Library.a
  *
  * Configuração:
  * - Library search path: caminho/para/a/biblioteca
  * - Library name: hal_BDL_Library
  *
  * Após essa configuração, o processo de build será capaz de localizar
  * corretamente os protótipos das funções durante a compilação e os
  * símbolos binários durante a etapa de linkagem.
  *
  * @note
  * Esta implementação é uma adaptação da versão **CMSIS neopixel_V1A**
  * para a arquitetura **HAL**, mantendo o mesmo princípio de geração
  * de sinal por **timer + DMA**.
  *
  * @warning
  * O buffer DMA deve conter os bits codificados do protocolo WS2812
  * além dos slots de reset necessários para garantir o latch dos LEDs.
  *
  * @date      07/03/2026
  * @author    Wu Shin-Ting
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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ws2812_pwm.h"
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
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */

  /* Inicializar com a quantidade máxima, 25 LEDs */
  ws2812_color_init(25);
  ws2812_pwm_init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  ws2812_set_brightness(50);   /* intensidade da cor */

  ws2812_fill_slots ();     /* preencher os slots que marcam fim da cadeia de LEDs */

  ws2812_fill(255, 50, 0);  /* preencher o buffer dos LEDs com "orange" */

  ws2812_pwm_show();			  /* mostrar nos LEDs */

  HAL_Delay (100);            /* tempo de espera */

  /* setar no buffer o gradiente linear aritmético entre verde (LED 3) a azul (LED 13) */
  ws2812_set_pixel_line_gradient(3, 13, 0, 255, 0, 0, 0, 255);

  ws2812_pwm_show();   /* mostra nos LEDs */

  HAL_Delay (100);            /* tempo de espera */

  ws2812_set_pixel_line(14, 16, 255, 0, 0); /* setar no buffer a cor vermelha do LED 14 a 16 */

  ws2812_pwm_show();

  HAL_Delay (100);            /* tempo de espera */

  ws2812_set_pixel(20, 255, 255, 255);

  ws2812_pwm_show();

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

      ws2812_pwm_show();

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
