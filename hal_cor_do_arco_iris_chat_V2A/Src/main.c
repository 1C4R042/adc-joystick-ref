/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @author         : Pedro Henrique Guerra
  * @date		    : 20/1/2026
  * @brief          : Aplica a transição de cores do arco-íris através de um LED RGB
  * @details
  * Este firmware implementa um efeito de transição de cores em um LED RGB
  * utilizando modulação PWM em três canais de temporizadores do microcontrolador.
  *
  * O sistema percorre um conjunto de cores do espectro arco-íris e realiza
  * transições suaves entre elas por interpolação linear.
  *
  * Fluxo de funcionamento:
  * - Inicialização do HAL
  * - Configuração do clock
  * - Inicialização de GPIO e temporizadores
  * - Ativação do PWM
  * - Execução da sequência de cores com transição suave
  *
  * Os canais PWM utilizados são:
  * - TIM2 CH1 → Azul
  * - TIM3 CH2 → Verde
  * - TIM2 CH3 → Vermelho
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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/**
 * @def PWM_STEPS
 * @brief Número de passos utilizados para interpolação entre duas cores.
 */
#define PWM_STEPS      100
/**
 * @def COLOR_HOLD_MS
 * @brief Tempo em milissegundos que cada cor permanece estática.
 */
#define COLOR_HOLD_MS  3000
/**
 * @def TRANSITION_MS
 * @brief Tempo total da transição entre duas cores consecutivas.
 */
#define TRANSITION_MS  2000
/**
 * @def RAINBOW_SIZE
 * @brief Número total de cores presentes na tabela de cores do arco-íris.
 */
#define RAINBOW_SIZE (sizeof(rainbow) / sizeof(rainbow[0]))
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/**
 * @brief Tabela de cores do espectro arco-íris.
 *
 * Cada entrada representa uma cor no formato:
 * {R, G, B}
 *
 * Os valores correspondem ao duty cycle aplicado ao PWM
 * de cada canal RGB.
 */
static const uint16_t rainbow[][3] =
{
    {1023,   0,   0},   /**< Vermelho */
    {1023, 165,   0},   /**< Laranja */
    {1023,1023,   0},   /**< Amarelo */
    {   0,1023,   0},   /**< Verde */
    {   0,   0,1023},   /**< Azul */
    {  75,   0, 130},   /**< Anil */
    { 238, 130, 238}    /**< Violeta */
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void);
static void set_rgb(uint16_t r, uint16_t g, uint16_t b);
static void transition(const uint16_t *from, const uint16_t *to);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  Ponto de entrada da aplicação.
  *
  * @details
  * Esta função executa as seguintes etapas:
  *
  * 1. Inicialização do HAL
  * 2. Configuração do clock do sistema
  * 3. Inicialização de periféricos (GPIO e timers)
  * 4. Inicialização dos canais PWM
  * 5. Execução da sequência de cores do arco-íris
  *
  * Após a execução da sequência de cores, o sistema entra em
  * modo de espera utilizando a instrução WFI (Wait For Interrupt).
  *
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
  MX_TIM2_Init();
  MX_TIM3_Init();
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  /* USER CODE BEGIN 2 */
  for (uint32_t i = 0; i < RAINBOW_SIZE; i++)
      {
          set_rgb(rainbow[i][0], rainbow[i][1], rainbow[i][2]);

          HAL_Delay(COLOR_HOLD_MS);

          if (i < RAINBOW_SIZE-1)
          {
              transition(rainbow[i], rainbow[i+1]);
          }
      }

   set_rgb(0,0,0);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
	  __WFI();
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
 * @brief Configura o clock principal do sistema.
 * @details Inicializa os clocks do processador e dos barramentos
 * AHB e APB utilizando o oscilador interno HSI.
 *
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
 * @brief Atualiza os duty cycles PWM dos canais RGB.
 *
 * @param r Valor PWM do canal vermelho
 * @param g Valor PWM do canal verde
 * @param b Valor PWM do canal azul
 *
 * @details
 * Cada valor é aplicado diretamente ao registrador CCR
 * correspondente do timer responsável pelo canal PWM.
 */

static void set_rgb(uint16_t r, uint16_t g, uint16_t b)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, r);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, g);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, b);
}

/**
 * @brief Realiza transição suave entre duas cores.
 *
 * @param from Ponteiro para a cor inicial no formato RGB.
 * @param to Ponteiro para a cor final no formato RGB.
 *
 * @details
 * A transição é feita através de interpolação linear em
 * @ref PWM_STEPS passos, atualizando gradualmente os valores
 * PWM de cada canal.
 */

static void transition(const uint16_t *from, const uint16_t *to)
{
    for (uint32_t i = 0; i < PWM_STEPS; i++)
    {
        uint16_t r = from[0] + (i * (to[0] - from[0])) / PWM_STEPS;
        uint16_t g = from[1] + (i * (to[1] - from[1])) / PWM_STEPS;
        uint16_t b = from[2] + (i * (to[2] - from[2])) / PWM_STEPS;

        set_rgb(r,g,b);

        HAL_Delay(TRANSITION_MS / PWM_STEPS);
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
