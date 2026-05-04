/**
 ******************************************************************************
 * @file           : main.c
 * @author         : Chao Ho Chih
 * @date		   : 20/03/2026
 * @brief          : hal_micro_V1_FFT
 * 			Este projeto precisa da biblioteca ws2812_spi e ws2812_color
 * 			fornecido pela Ting para a interface com a matriz de leds da BitDogLab.
 *
 * 			Recursos do STM32F411:
 * 			ADC: PB0
 * 			SPI + DMA: PA10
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
#include "spi.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ws2812_spi.h"
#include "ws2812_color.h"
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/**
 * @brief Offset do ADC correspondente a 1,65 V.
 *
 * Considerando Vref = 3,3 V e ADC de 12 bits (0–4095),
 * o valor central do microfone fica próximo de:
 *
 * 1.65 / 3.3 * 4096 ≈ 2048
 */
#define ADC_OFFSET 2048.0f

/**
 * @brief Quantidade de colunas na matriz de LEDs
 */
#define NEOPIXEL_COLS   5

/**
 * @brief Quantidade de linhas na matriz de LEDs
 */
#define NEOPIXEL_ROWS   5

/**
 * @brief Quantidade total de LEDs.
 */
#define NEOPIXEL_LEDS   (NEOPIXEL_COLS * NEOPIXEL_ROWS)

/**
 * @brief Sinal de áudio amostrado via ADC (monitorável via Live Expression)
 */
uint16_t adc_value;

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static uint16_t adc_read_pb0(void);
static void color_gradient(float percentage, uint8_t *r, uint8_t *g, uint8_t *b);
static void set_pixel(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b);
static void set_pixel(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b);
static inline void update_display(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/**
 * @brief Lê uma conversão do ADC no canal PB0 (ADC1_IN8).
 *
 * @return Valor do ADC (0–4095).
 */
static uint16_t adc_read_pb0(void)
{
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
    return HAL_ADC_GetValue(&hadc1);
}

/**
 * @brief Calcula uma cor RGB em gradiente azul→verde→vermelho.
 *
 * @param[in] percentage Valor normalizado entre 0.0 e 1.0.
 * @param[out] r Ponteiro para componente vermelha.
 * @param[out] g Ponteiro para componente verde.
 * @param[out] b Ponteiro para componente azul.
 */
static void color_gradient(float percentage,
                           uint8_t *r,
                           uint8_t *g,
                           uint8_t *b)
{
    if (percentage < 0.5f) {
        /* Azul → Verde */
        *r = 0;
        *g = (uint8_t)(510.0f * percentage);
        *b = 255 - *g;
    } else {
        /* Verde → Vermelho */
        *g = 255 - (uint8_t)(510.0f * (percentage - 0.5f));
        *r = 255 - *g;
        *b = 0;
    }
}

/**
 * @brief Define um pixel da matriz 5×5 considerando origem no canto inferior esquerdo.
 *
 * O mapeamento corresponde exatamente ao usado no código MicroPython:
 * index = (NEOPIXEL_ROWS - 1 - y) * NEOPIXEL_COLS + x
 *
 * @param[in] x Coordenada X (0–4).
 * @param[in] y Coordenada Y (0–4).
 * @param[in] r Vermelho (0–255).
 * @param[in] g Verde (0–255).
 * @param[in] b Azul (0–255).
 */
static void set_pixel(uint8_t x, uint8_t y,
                      uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t index = (NEOPIXEL_ROWS - 1 - y) * NEOPIXEL_COLS + x;
    ws2812_set_pixel(index, r, g, b);
}

/**
 * @brief Atualiza o display Neopixel (envia os dados).
 */
static inline void update_display(void)
{
    ws2812_spi_show();
}

/**
 * @brief Implementa um VU meter logarítmico baseado no sinal do microfone.
 *
 * A intensidade do áudio é calculada subtraindo o offset DC do microfone,
 * amplificando o valor e aplicando uma escala logarítmica para melhor
 * resposta visual.
 *
 * O display só é atualizado quando o número de LEDs acesos muda,
 * reduzindo cintilação e carga de CPU.
 *
 * @param adc_value Valor atual do ADC (0–4095).
 * @param last_value Último número de LEDs acesos.
 *
 * @return Novo número de LEDs acesos.
 */
uint8_t vu_meter(uint16_t adc_value, uint8_t last_value)
{
    float volume;
    float volume_ratio;
    uint8_t num_leds_lit;

    /* Remove offset DC e garante valor positivo */
    volume = (float)adc_value - ADC_OFFSET;
    if (volume < 0.0f) {
        volume = 0.0f;
    }

    /* Ganho semelhante ao código MicroPython */
    volume *= 3.0f;

    volume_ratio = volume / 4096.0f;

    /* Escala logarítmica */
    num_leds_lit = (uint8_t)(
        NEOPIXEL_LEDS * log10f(1.0f + 9.0f * volume_ratio)
    );

    if (num_leds_lit != last_value) {

        /* Limpa matriz */
        for (uint8_t i = 0; i < NEOPIXEL_LEDS; i++) {
            ws2812_set_pixel(i, 0, 0, 0);
        }

        /* Acende LEDs conforme nível */
        for (uint8_t i = 0; i < num_leds_lit; i++) {
            uint8_t x = i % NEOPIXEL_COLS;
            uint8_t y = i / NEOPIXEL_COLS;

            uint8_t r, g, b;
            color_gradient((float)i / (NEOPIXEL_LEDS - 1), &r, &g, &b);
            set_pixel(x, y, r, g, b);
        }

        update_display();
    }

    return num_leds_lit;
}
/* USER CODE END 0 */

/**
 * @brief Ponto de entrada principal do firmware.
 *
 * Inicializa o clock do sistema para 16 MHz utilizando o HSI,
 * configura o ADC1 para leitura do microfone conectado ao pino
 * PB0 (ADC1_IN8), inicializa a matriz de LEDs WS2812 (5×5) e
 * executa continuamente um VU meter baseado no nível de áudio.
 *
 * O comportamento é funcionalmente equivalente ao laço infinito
 * do código MicroPython rodando no Raspberry Pi Pico:
 *
 * @code
 * while True:
 *     adc_value = adc.read_u16()
 *     last_value = vu_meter(adc_value, last_value)
 *     time.sleep(0.01)
 * @endcode
 *
 * @return Nunca retorna.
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
  MX_ADC1_Init();
  MX_DMA_Init();
  MX_SPI5_Init();
  /* USER CODE BEGIN 2 */
  ws2812_color_init(NEOPIXEL_LEDS);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  adc_value = adc_read_pb0();               /* Leitura do microfone */
	  last_value = vu_meter(adc_value, last_value);

	  HAL_Delay (10);                             /* ≈ time.sleep(0.01) */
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
