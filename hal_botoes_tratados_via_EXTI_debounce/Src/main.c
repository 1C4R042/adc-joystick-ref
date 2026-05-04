/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           	: main.c
 * @brief          	: Reimplementação de botoes_tratados_via_EXTI_debounce
 * @date			: 1/2/2026
 * @author			: Wu Shin-Ting
 * @note			: Apesar do nome "Callback", a função HAL_GPIO_EXTI_Callback() NÃO roda no fluxo normal do main().
 * Ela é chamada a partir do handler de interrupção (EXTI_IRQHandler), ou seja, roda dentro de uma ISR.
 *
 * Por isso, funções bloqueantes como HAL_Delay() não devem ser usadas aqui:
 * - HAL_Delay() depende da base de tempo da HAL (uwTick), que é incrementada via SysTick (interrupção).
 * - Durante uma ISR, o SysTick pode não executar (por prioridade/mascaramento de interrupções),
 *   fazendo HAL_GetTick() "congelar" e o HAL_Delay() travar ou ter temporização incorreta.
 *
 * Solução correta: a ISR deve ser curta e apenas sinalizar um evento (flag/queue/notify),
 * e o delay deve ser feito fora da ISR (no main ou em uma task do RTOS).
 *
 * Nesta implementação, como quebra-galho, usamos um laço de espera (My_BusyWaitDelay), que não depende do SysTick.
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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DEBOUNCE_MS 2
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t button_event = 0;
volatile uint8_t button_id = 0;
volatile uint8_t rising_edge = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void All_LEDs_Off(void);
static void Set_LED_R(void);
static void Set_LED_B(void);
static void Set_LED_G(void);
static void My_BusyWaitDelay(volatile uint32_t);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
 * @brief Delay por espera ativa (busy-wait) baseado em número de iterações.
 *
 * Esta função implementa um atraso bloqueante executando um laço que realiza
 * uma instrução NOP a cada iteração. A duração do atraso depende da frequência
 * do clock da CPU e das otimizações do compilador.
 *
 * @param[in] cycles Número de iterações do laço a executar.
 *
 * @note Este delay não é preciso em milissegundos. Cada iteração consome mais
 * de um ciclo de CPU (decremento, comparação, desvio e NOP).
 *
 * @note Esta função não depende do SysTick/tick da HAL, portanto pode ser usada
 * mesmo quando a base de tempo da HAL não está avançando (por exemplo, dentro
 * de callbacks executadas no contexto de interrupção).
 *
 * @warning Função bloqueante que desperdiça CPU. Evite seu uso em tasks do
 * FreeRTOS; prefira osDelay()/vTaskDelay() quando possível.
 */
static void My_BusyWaitDelay(volatile uint32_t cycles)
{
    while (cycles--)
    {
        __NOP();
    }
}

/**
 * @brief Desliga todos os LEDs do LED RGB.
 *
 * @details
 * Coloca em nível lógico baixo (RESET) os pinos associados aos LEDs
 * vermelho, azul e verde (PA2, PA5 e PA7), garantindo que nenhum LED
 * permaneça aceso.
 *
 * @note
 * Considera-se que os LEDs são acionados em nível alto (GPIO_PIN_SET).
 */
static void All_LEDs_Off(void)
{
    HAL_GPIO_WritePin(GPIOA, LED_R_Pin | LED_B_Pin | LED_G_Pin, GPIO_PIN_RESET);
}

/**
 * @brief Acende apenas o LED vermelho e apaga os demais.
 *
 * @details
 * Coloca o pino do LED vermelho em nível lógico alto (SET) e garante
 * que os LEDs azul e verde sejam desligados (RESET).
 *
 * @note
 * LED vermelho mapeado no pino PA2.
 */
static void Set_LED_R(void)
{
    HAL_GPIO_WritePin(GPIOA, LED_R_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, LED_B_Pin | LED_G_Pin, GPIO_PIN_RESET);
}

/**
 * @brief Acende apenas o LED azul e apaga os demais.
 *
 * @details
 * Coloca o pino do LED azul em nível lógico alto (SET) e garante
 * que os LEDs vermelho e verde sejam desligados (RESET).
 *
 * @note
 * LED azul mapeado no pino PA5.
 */
static void Set_LED_B(void)
{
    HAL_GPIO_WritePin(GPIOA, LED_B_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, LED_R_Pin | LED_G_Pin, GPIO_PIN_RESET);
}

/**
 * @brief Acende apenas o LED verde e apaga os demais.
 *
 * @details
 * Coloca o pino do LED verde em nível lógico alto (SET) e garante
 * que os LEDs vermelho e azul sejam desligados (RESET).
 *
 * @note
 * LED verde mapeado no pino PA7.
 */
static void Set_LED_G(void)
{
    HAL_GPIO_WritePin(GPIOA, LED_G_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, LED_R_Pin | LED_B_Pin, GPIO_PIN_RESET);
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
  All_LEDs_Off();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if (button_event)
	  {
		  /* Borda de subida: soltar botão -> apaga tudo */
		  if (rising_edge)
		  {
			  All_LEDs_Off();
			  continue;
		  }

		  /* Borda de descida: pressionar -> acende correspondente */
		  switch (button_id)
		  {
		  case 12: /* Botão A -> LED vermelho */
			  Set_LED_R();
			  break;

		  case 15: /* Botão B -> LED azul */
			  Set_LED_B();
			  break;

		  case 5:  /* Botão C -> LED verde */
			  Set_LED_G();
			  break;

		  default:
			  break;
		  }

		  button_event = 0;
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  }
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
/* ============================================================
 * Callback HAL de EXTI (ISR "abstrata")
 * ============================================================ */
/**
 * @brief Trata interrupções externas (EXTI) associadas a pinos GPIO.
 *
 * @details
 * Esta rotina é executada quando ocorre uma interrupção EXTI em um dos pinos
 * configurados para detecção de borda (subida e/ou descida). Após um pequeno
 * atraso de debounce, a função identifica qual botão gerou a interrupção e
 * registra:
 * - o identificador do botão acionado (button_id);
 * - o tipo de borda detectada (rising_edge);
 * - a ocorrência do evento (button_event).
 *
 * O tipo de borda é inferido pela leitura do nível lógico atual do pino:
 * - GPIO_PIN_SET  -> borda de subida (botão liberado, pull-up mantém nível alto)
 * - GPIO_PIN_RESET -> borda de descida (botão pressionado, nível vai a 0)
 *
 * Mapeamento de botões:
 * - Botão A: PB12 -> button_id = 12
 * - Botão B: PA15 -> button_id = 15
 * - Botão C: PB5  -> button_id = 5
 *
 * @param[in] GPIO_Pin
 * Pino GPIO responsável pela interrupção EXTI (máscara do pino, ex.: GPIO_PIN_12).
 *
 * @note
 * Esta implementação utiliza debounce por atraso bloqueante (HAL_Delay),
 * o que aumenta o tempo de execução da ISR e pode impactar a latência do sistema.
 *
 * @warning
 * Evite o uso de delays bloqueantes em rotinas de interrupção em aplicações
 * críticas ou com múltiplas fontes de interrupção.
 */
void HAL_GPIO_EXTI_Callback (uint16_t GPIO_Pin)
{
	/*
	 * Clock = 16 MHz → 16.000.000 ciclos/s
	 * 20 ms = 0,02 s
	 * 16000000×0,02=320000 ciclos
	 * Supondo ~5 ciclos/iteração
	 * 320000/5 ~ 65000
	 *
	 */
	My_BusyWaitDelay (65000);

    if (GPIO_Pin == Botao_A_Pin) /* PB12 */
    {
        button_id = 12;
        rising_edge = (HAL_GPIO_ReadPin(Botao_A_GPIO_Port, Botao_A_Pin) == GPIO_PIN_SET) ? 1 : 0;
        button_event = 1;
    }
    else if (GPIO_Pin == Botao_B_Pin) /* PA15 */
    {
        button_id = 15;
        rising_edge = (HAL_GPIO_ReadPin(Botao_B_GPIO_Port, Botao_B_Pin) == GPIO_PIN_SET) ? 1 : 0;
        button_event = 1;
    }
    else if (GPIO_Pin == Botao_C_Pin) /* PB5 */
    {
        button_id = 5;
        rising_edge = (HAL_GPIO_ReadPin(Botao_C_GPIO_Port, Botao_C_Pin) == GPIO_PIN_SET) ? 1 : 0;
        button_event = 1;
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
