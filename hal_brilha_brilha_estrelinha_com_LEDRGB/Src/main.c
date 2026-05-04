/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @author         : Pedro Henrique Guerra
  * @date		    : 20/1/2026
  * @brief          : Demonstra o uso de TIMERS para o controle do Buzzer e um LED RGB
  *
  * @details
  * Este firmware implementa um sistema embarcado que toca uma sequência
  * musical utilizando um buzzer controlado por PWM enquanto altera a cor
  * de um LED RGB sincronizado com cada nota da música.
  *
  * O controle do buzzer é realizado através do Timer 5 gerando PWM cuja
  * frequência é ajustada dinamicamente para representar diferentes notas
  * musicais. O LED RGB é controlado por três canais PWM distribuídos entre
  * os timers TIM2 e TIM3.
  *
  * A música é definida como um vetor de estruturas contendo:
  * - frequência da nota
  * - intensidade das cores RGB
  * - duração relativa da nota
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

/**
 * @struct Nota
 * @brief Estrutura que representa uma nota musical e sua configuração visual.
 *
 * @details
 * Cada elemento desta estrutura descreve uma etapa da música contendo:
 * - frequência da nota reproduzida pelo buzzer
 * - intensidade das cores RGB associadas
 * - duração relativa da nota
 */

typedef struct {
    uint16_t freq;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t dur;
} Nota;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/**
 * @def SYSCLK_HZ
 * @brief Frequência do clock do sistema em Hz.
 */
#define SYSCLK_HZ 16000000U

/**
 * @def LED_PWM_MAX
 * @brief Valor máximo utilizado para o duty cycle do PWM do LED.
 */
#define LED_PWM_MAX 1000

/**
 * @def C4
 * @brief nota C4 e sua respectiva frequência audível
 */
#define C4 261
/**
 * @def D4
 * @brief nota D4 e sua respectiva frequência audível
 */
#define D4 294
/**
 * @def E4
 * @brief nota E4 e sua respectiva frequência audível
 */
#define E4 329
/**
 * @def F4
 * @brief nota F4 e sua respectiva frequência audível
 */
#define F4 349
/**
 * @def G4
 * @brief nota G4 e sua respectiva frequência audível
 */
#define G4 392
/**
 * @def A4
 * @brief nota A4 e sua respectiva frequência audível
 */
#define A4 440
/**
 * @def B4
 * @brief nota B4 e sua respectiva frequência audível
 */
#define B4 494
/**
 * @def C5
 * @brief nota C5 e sua respectiva frequência audível
 */
#define C5 523
/**
 * @def PAUSA
 * @brief valor do intervalo entre cada nota
 */
#define PAUSA 0
/**
 * @def MUSICA_LEN
 * @brief tamanho da musica a ser tocada
 */
#define MUSICA_LEN (sizeof(musica)/sizeof(Nota))
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/**
 * @brief Sequência de notas que compõem a música.
 *
 * @details
 * Cada elemento define:
 * - frequência da nota
 * - cor do LED RGB
 * - duração relativa da nota
 *
 * A música executada é uma variação de "Brilha brilha estrelinha".
 */
static const Nota musica[] = {
		{C4,255,0,0,1},{C4,255,0,0,1},{G4,0,0,255,1},{G4,0,0,255,1},
		{A4,75,0,130,1},{A4,75,0,130,1},{G4,0,0,255,2},

		{F4,0,255,0,1},{F4,0,255,0,1},{E4,255,255,0,1},{E4,255,255,0,1},
		{D4,255,127,0,1},{D4,255,127,0,1},{C4,255,0,0,2},

		{G4,0,0,255,1},{G4,0,0,255,1},{F4,0,255,0,1},{F4,0,255,0,1},
		{E4,255,255,0,1},{E4,255,255,0,1},{D4,255,127,0,2},

		{G4,0,0,255,1},{G4,0,0,255,1},{F4,0,255,0,1},{F4,0,255,0,1},
		{E4,255,255,0,1},{E4,255,255,0,1},{D4,255,127,0,2},

		{C4,255,0,0,1},{C4,255,0,0,1},{G4,0,0,255,1},{G4,0,0,255,1},
		{A4,75,0,130,1},{A4,75,0,130,1},{G4,0,0,255,2},

		{F4,0,255,0,1},{F4,0,255,0,1},{E4,255,255,0,1},{E4,255,255,0,1},
		{D4,255,127,0,1},{D4,255,127,0,1},{C4,255,0,0,2},
};
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void led_set_rgb(uint8_t r, uint8_t g, uint8_t b);
void buzzer_set_freq(uint16_t freq);
void tocar_musica(void);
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
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM5_Init();

  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim5, TIM_CHANNEL_2);
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
	 tocar_musica();
	 HAL_Delay(5000);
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

/**
 * @brief Ajusta a frequência do buzzer utilizando PWM.
 *
 * @param freq Frequência desejada em Hz.
 *
 * @details
 * A frequência é obtida ajustando o valor do registrador ARR do Timer 5.
 * O duty cycle é configurado para 50% para gerar uma onda quadrada.
 *
 * Caso a frequência seja zero, o buzzer é desligado.
 */

void buzzer_set_freq(uint16_t freq)
{
    if(freq == 0)
    {
        __HAL_TIM_SET_COMPARE(&htim5, TIM_CHANNEL_2, 0);
        return;
    }

    uint32_t arr = SYSCLK_HZ / freq;

    __HAL_TIM_SET_AUTORELOAD(&htim5, arr);
    __HAL_TIM_SET_COMPARE(&htim5, TIM_CHANNEL_2, arr / 2);

    __HAL_TIM_SET_COUNTER(&htim5, 0);      // zera contador
    htim5.Instance->EGR = TIM_EGR_UG;      // força update imediato
}

/**
 * @brief Define a cor do LED RGB utilizando PWM.
 *
 * @param r Intensidade do canal vermelho (0–255)
 * @param g Intensidade do canal verde (0–255)
 * @param b Intensidade do canal azul (0–255)
 *
 * @details
 * Os valores de intensidade são escalados para o valor máximo de PWM
 * definido por LED_PWM_MAX e enviados para os canais PWM dos timers
 * responsáveis pelo LED RGB.
 */

void led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, (r * LED_PWM_MAX) / 255);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, (g * LED_PWM_MAX) / 255);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, (b * LED_PWM_MAX) / 255);
}

/**
 * @brief Executa a sequência musical definida no vetor musica[].
 *
 * @details
 * Para cada nota da sequência:
 * - configura a frequência do buzzer
 * - define a cor do LED RGB
 * - aguarda o tempo correspondente à duração da nota
 *
 * Entre cada nota é inserida uma pequena pausa para melhorar
 * a separação auditiva entre os sons.
 */

void tocar_musica(void)
{
    for(uint32_t i = 0; i < MUSICA_LEN; i++)
    {
        buzzer_set_freq(musica[i].freq);
        led_set_rgb(musica[i].r, musica[i].g, musica[i].b);

        HAL_Delay(400 * musica[i].dur);

        buzzer_set_freq(0);
        led_set_rgb(0,0,0);

        HAL_Delay(70);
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
