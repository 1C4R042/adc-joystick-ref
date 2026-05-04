/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : VU Meter com matriz WS2812 controlado por ADC acionado por trigger
  * @author         : Pedro Henrique Guerra
  * @date		    : 20/1/2026
  * @details
  * Este firmware realiza a leitura de um sinal analógico via ADC e o converte
  * em uma representação visual utilizando uma matriz 5x5 de LEDs WS2812.
  *
  * O sistema utiliza:
  * - ADC com interrupção para aquisição contínua
  * - Timer em Output Compare como trigger do ADC
  * - PWM para controle dos LEDs WS2812
  *
  * O valor do sinal é processado da seguinte forma:
  * - Remoção de offset DC
  * - Amplificação do sinal
  * - Normalização
  * - Compressão logarítmica (simulando percepção auditiva)
  *
  * A saída é exibida como um VU meter com gradiente de cores:
  * Azul → Verde → Vermelho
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
#include "dma.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
#include "ws2812_pwm.h"
#include "ws2812_color.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/** @def ADC_OFFSET
 *  @brief Offset do ADC para centralizar o sinal.
 */
#define ADC_OFFSET 2048.0f

/** @def NEOPIXEL_COLS
 *  @brief Número de colunas da matriz de LEDs.
 */
#define NEOPIXEL_COLS 5
/** @def NEOPIXEL_ROWS
 *  @brief Número de linhas da matriz de LEDs.
 */
#define NEOPIXEL_ROWS 5
/** @def NEOPIXEL_LEDS
 *  @brief Total de LEDs na matriz.
 */
#define NEOPIXEL_LEDS (NEOPIXEL_COLS * NEOPIXEL_ROWS)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;

volatile uint16_t adc_value;
volatile uint8_t adc_ready = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc);
static void color_gradient(float percentage, uint8_t *r, uint8_t *g, uint8_t *b);
static void set_pixel(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b);
static inline void update_display(void);
uint8_t vu_meter(uint16_t adc_value, uint8_t last_value);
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
  uint8_t last_value = 0;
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
  MX_ADC1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  ws2812_color_init(25);
  ws2812_pwm_init();
  HAL_TIM_OC_Start(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
  HAL_ADC_Start_IT(&hadc1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    adc_ready = 0;

	last_value = vu_meter(adc_value,last_value);

	HAL_Delay(10);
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
 * @brief Callback executado ao término da conversão ADC
 *
 * @details
 * Esta função é chamada automaticamente pela HAL sempre que uma
 * conversão ADC é finalizada (modo interrupção).
 *
 * O valor convertido é armazenado em uma variável global e uma flag
 * é levantada para indicar que novos dados estão disponíveis.
 *
 * @param hadc Ponteiro para a instância do ADC que gerou a interrupção
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == ADC1)
    {
        adc_value = HAL_ADC_GetValue(&hadc1);
        adc_ready = 1;
    }
}

/**
 * @brief Gera uma cor RGB baseada em uma porcentagem
 *
 * @details
 * Implementa um gradiente contínuo em duas fases:
 *
 * - Fase 1 (0.0 → 0.5):
 *   Azul (0,0,255) → Verde (0,255,0)
 *
 * - Fase 2 (0.5 → 1.0):
 *   Verde (0,255,0) → Vermelho (255,0,0)
 *
 * A transição é linear em cada segmento.
 *
 * @param percentage Valor normalizado entre 0.0 e 1.0
 * @param r Ponteiro para componente vermelha
 * @param g Ponteiro para componente verde
 * @param b Ponteiro para componente azul
 */
static void color_gradient(float percentage,
                           uint8_t *r,
                           uint8_t *g,
                           uint8_t *b)
{
    if (percentage < 0.5f) {

        *r = 0;
        *g = (uint8_t)(510.0f * percentage);
        *b = 255 - *g;

    } else {

        *g = 255 - (uint8_t)(510.0f * (percentage - 0.5f));
        *r = 255 - *g;
        *b = 0;

    }
}

/**
 * @brief Define a cor de um LED na matriz 2D
 *
 * @details
 * Converte coordenadas (x,y) para índice linear do buffer WS2812.
 *
 * A matriz é organizada de forma que:
 * - Origem (0,0) está no canto inferior esquerdo
 * - A conversão inverte o eixo Y para compatibilidade com o layout físico
 *
 * Fórmula:
 * index = (ROWS - 1 - y) * COLS + x
 *
 * @param x Coordenada horizontal (0 → COLS-1)
 * @param y Coordenada vertical (0 → ROWS-1)
 * @param r Intensidade vermelha (0–255)
 * @param g Intensidade verde (0–255)
 * @param b Intensidade azul (0–255)
 */
static void set_pixel(uint8_t x, uint8_t y,
                      uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t index = (NEOPIXEL_ROWS - 1 - y) * NEOPIXEL_COLS + x;

    ws2812_set_pixel(index, r, g, b);
}

/**
 * @brief Atualiza os LEDs WS2812 com os dados do buffer
 *
 * @details
 * Envia os dados via PWM utilizando protocolo temporizado dos WS2812.
 * Essa função deve ser chamada após qualquer modificação no buffer.
 */
static inline void update_display(void)
{
    ws2812_pwm_show();
}

/**
 * @brief Calcula e atualiza o VU meter baseado no ADC
 *
 * @param adc_value Valor lido do ADC
 * @param last_value Último número de LEDs acesos
 * @return uint8_t Novo número de LEDs acesos
 */
uint8_t vu_meter(uint16_t adc_value, uint8_t last_value)
{
    float volume;
    float volume_ratio;
    uint8_t num_leds_lit;

    volume = (float)adc_value - ADC_OFFSET;

    if (volume < 0)
        volume = 0;

    volume *= 3.0f;

    volume_ratio = volume / 4096.0f;

    num_leds_lit = (uint8_t)(
        NEOPIXEL_LEDS * log10f(1.0f + 9.0f * volume_ratio)
    );

    if(num_leds_lit != last_value)
    {

        for(uint8_t i=0;i<NEOPIXEL_LEDS;i++)
            ws2812_set_pixel(i,0,0,0);

        for(uint8_t i=0;i<num_leds_lit;i++)
        {

            uint8_t x = i % NEOPIXEL_COLS;
            uint8_t y = i / NEOPIXEL_COLS;

            uint8_t r,g,b;

            color_gradient((float)i/(NEOPIXEL_LEDS-1),&r,&g,&b);

            set_pixel(x,y,r,g,b);
        }

        update_display();
    }

    return num_leds_lit;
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
