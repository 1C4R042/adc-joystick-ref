/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Chao Ho Chih
 * @date		   : 10/03/2026
 * @brief          : hal_micro_V1_FFT
 * 			Este projeto precisa da biblioteca ws2812_pwm e ws2812_color
 * 			fornecido para a interface com a matriz de leds da BitDogLab.
 *
 * 			Recursos do STM32F411:
 * 			DMA + PWM (TIM1_CH3): PA10
 * 			DAC: PB0
 * 			Clock do sistema: 16MHz (HSI - configuração padrão)
 * 			PSC = 2 e ARR = 10
 ******************************************************************************
 * @note Este código foi desenvolvido para fins didáticos. Código-fonte em HAL adaptado do código-fonte da Professora Ting no
 *       repositório https://gitlab.unicamp.br/teaching/bitdoglab/blackpill/display_oled/-/tree/main/BitDog_no_centro_do_OLED
 *
 * @warning Certifique-se de configurar corretamente o clock do sistema.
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
#include "ws2812_pwm.h"
#include "ws2812_color.h"
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* --------------------------------------------------------------------
 * Configurações do sistema
 * ------------------------------------------------------------------*/
#define NEOPIXEL_COLS    5
#define NEOPIXEL_ROWS    5
#define NEOPIXEL_LEDS    (NEOPIXEL_COLS * NEOPIXEL_ROWS)

/* --------------------------------------------------------------------
 * Configurações do microfone (equivalentes ao código Python)
 * ------------------------------------------------------------------*/
#define ADC_SAMPLES      50
#define MIC_MEAN         2048.0f     /**< Offset DC (~1.65 V) */
#define SENSITIVITY      50.0f       /**< Limiar mínimo de detecção */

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
uint16_t adc_read(void);
static float get_amplitude(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief Realiza uma conversão ADC por polling.
 *
 * @return Valor convertido (0–4095).
 */
uint16_t adc_read(void)
{
    HAL_ADC_Start(&hadc1);
    //HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
    HAL_ADC_PollForConversion(&hadc1, 10);
    return HAL_ADC_GetValue(&hadc1);
}

/**
 * @brief Calcula a amplitude média do sinal do microfone.
 *
 * A função:
 *  - coleta múltiplas amostras do ADC
 *  - calcula a média
 *  - retorna o desvio absoluto em relação ao valor médio do microfone
 *
 * @return Amplitude estimada do sinal.
 */
static float get_amplitude(void)
{
    uint32_t sum = 0;

    for (uint32_t i = 0; i < ADC_SAMPLES; i++) {
        sum += adc_read();
    }

    float avg = (float)sum / ADC_SAMPLES;
    return fabsf(avg - MIC_MEAN);
}

/**
 * @brief Atualiza a matriz Neopixel conforme a amplitude do áudio.
 *
 * @param amplitude Amplitude calculada do sinal.
 */
static void update_leds(float amplitude)
{
	ws2812_fill(0, 0, 0);

    if (amplitude > SENSITIVITY) {

        uint32_t num_leds =
            (uint32_t)(NEOPIXEL_LEDS *
                       (amplitude / (MIC_MEAN * 0.5f)));

        if (num_leds > NEOPIXEL_LEDS) {
            num_leds = NEOPIXEL_LEDS;
        }

        for (uint32_t i = 0; i < num_leds; i++) {
        	ws2812_set_pixel(i, 0, 10, 0);  /* Verde */
        }
    }

    ws2812_pwm_show();
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* Inicializar com a quantidade máxima, 25 LEDs */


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
  /* Inicializar com a quantidade máxima, 25 LEDs */
  ws2812_color_init(NEOPIXEL_LEDS);
  ws2812_pwm_init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
  float amplitude = get_amplitude();
  update_leds(amplitude);
  HAL_Delay (100);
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
