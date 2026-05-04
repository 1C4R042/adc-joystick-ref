/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : VU Meter com matriz WS2812 controlada por ADC
  * @author         : Pedro Henrique Guerra
  * @date		    : 20/1/2026
  * @details
  * Este firmware implementa um medidor de nível de sinal (VU Meter)
  * utilizando uma matriz de LEDs endereçáveis WS2812.
  *
  * O nível de entrada é obtido através do conversor analógico-digital (ADC)
  * do microcontrolador STM32. O valor lido é processado e convertido em uma
  * representação visual em uma matriz 5x5 de LEDs.
  *
  * A intensidade do sinal é convertida em número de LEDs acesos utilizando
  * uma escala logarítmica, simulando o comportamento de VU meters analógicos.
  *
  * Cada LED da matriz representa um nível de intensidade do sinal.
  * As cores variam gradualmente de azul → verde → vermelho.
  *
  * Arquitetura do sistema:
  *
  * ADC → processamento do sinal → mapeamento logarítmico →
  * geração de gradiente de cor → atualização da matriz WS2812
  *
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

/**
 * @def ADC_OFFSET
 * @brief Offset aplicado ao sinal analógico.
 *
 * Utilizado para remover o valor DC do sinal de entrada.
 * Em aplicações de áudio, o sinal costuma estar centrado em Vref/2.
 */

#define ADC_OFFSET 2048.0f

/**
 * @def NEOPIXEL_COLS
 * @brief Número de colunas da matriz de LEDs.
 */

#define NEOPIXEL_COLS 5

/**
 * @def NEOPIXEL_ROWS
 * @brief Número de linhas da matriz de LEDs.
 */
#define NEOPIXEL_ROWS 5

/**
 * @def NEOPIXEL_LEDS
 * @brief Número total de LEDs da matriz.
 */
#define NEOPIXEL_LEDS (NEOPIXEL_COLS * NEOPIXEL_ROWS)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/**
 * @brief Handle do ADC utilizado para leitura do sinal analógico.
 */

extern ADC_HandleTypeDef hadc1;

/**
 * @brief Timer responsável pela geração do PWM utilizado
 * para controle dos LEDs WS2812.
 */

extern TIM_HandleTypeDef htim1;

/**
 * @brief Último valor convertido pelo ADC.
 */

volatile uint16_t adc_value;

/**
 * @brief Flag que indica que uma conversão ADC foi finalizada.
 *
 * Utilizada para sincronizar a leitura entre a interrupção
 * e o loop principal.
 */

volatile uint8_t adc_ready = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc);
static void color_gradient(float percentage, uint8_t *r, uint8_t *g, uint8_t *b);
static void set_pixel(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b);
static inline void update_display(void);
uint8_t vu_meter(uint16_t adc_value, uint8_t last_value);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
  * @brief Ponto de entrada principal da aplicação.
  *
  * @details
  * Esta função inicializa todos os periféricos necessários e executa
  * continuamente a leitura do sinal analógico.
  *
  * Fluxo principal:
  *
  * 1. Inicia uma conversão ADC
  * 2. Aguarda a interrupção de término da conversão
  * 3. Processa o valor lido
  * 4. Atualiza o VU Meter na matriz de LEDs
  *
  * @retval int
  */
/* USER CODE END 0 */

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

  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
  ws2812_color_init(25);
  ws2812_pwm_init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
	adc_ready = 0;

	HAL_ADC_Start_IT(&hadc1);

	while(!adc_ready);

	last_value = vu_meter(adc_value,last_value);

	HAL_Delay(10);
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
 * @brief Callback executado quando uma conversão ADC é concluída.
 *
 * @param hadc Ponteiro para a estrutura do ADC que gerou a interrupção.
 *
 * @details
 * Esta função é chamada automaticamente pela HAL quando o ADC finaliza
 * uma conversão em modo de interrupção.
 *
 * O valor convertido é armazenado em @ref adc_value e a flag
 * @ref adc_ready é ativada para informar ao loop principal
 * que o dado está disponível.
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
 * @brief Calcula a cor correspondente a uma posição no gradiente.
 *
 * @param percentage Valor normalizado entre 0 e 1.
 * @param r Ponteiro para o componente vermelho.
 * @param g Ponteiro para o componente verde.
 * @param b Ponteiro para o componente azul.
 *
 * @details
 * Gera um gradiente de cor utilizado no VU Meter:
 *
 * azul → verde → vermelho
 *
 * O gradiente permite identificar visualmente diferentes
 * níveis de intensidade do sinal.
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
 * @brief Define a cor de um LED na matriz.
 *
 * @param x Coordenada horizontal do LED
 * @param y Coordenada vertical do LED
 * @param r Intensidade do componente vermelho
 * @param g Intensidade do componente verde
 * @param b Intensidade do componente azul
 *
 * @details
 * Converte as coordenadas (x,y) em um índice linear utilizado
 * pela biblioteca WS2812.
 *
 * O cálculo considera a orientação da matriz de LEDs.
 */

static void set_pixel(uint8_t x, uint8_t y,
                      uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t index = (NEOPIXEL_ROWS - 1 - y) * NEOPIXEL_COLS + x;

    ws2812_set_pixel(index, r, g, b);
}

/**
 * @brief Atualiza o estado da matriz de LEDs.
 *
 * @details
 * Envia os dados armazenados no buffer de LEDs para a cadeia
 * WS2812 utilizando PWM + DMA.
 */

static inline void update_display(void)
{
    ws2812_pwm_show();
}

/**
 * @brief Calcula o nível do VU Meter e atualiza a matriz de LEDs.
 *
 * @param adc_value Valor bruto lido do ADC.
 * @param last_value Último número de LEDs acesos.
 *
 * @return Número atual de LEDs acesos.
 *
 * @details
 * Esta função executa o processamento principal do firmware:
 *
 * 1. Remove o offset do sinal
 * 2. Amplifica o sinal para melhorar sensibilidade
 * 3. Normaliza o valor para a faixa 0–1
 * 4. Aplica uma escala logarítmica para simular resposta de VU Meter
 * 5. Calcula quantos LEDs devem ser acesos
 * 6. Atualiza a matriz com gradiente de cores
 *
 * A escala logarítmica é utilizada para melhorar a percepção visual
 * de sinais de baixa amplitude.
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
