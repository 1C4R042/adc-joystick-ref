/* USER CODE BEGIN Header */
/**
  * @file main.c
  * @brief Aplicação exemplo: Aquisição ADC sincronizada por Timer e envio via UART.
  *
  * @details
  * Esta aplicação demonstra o uso integrado dos seguintes periféricos:
  *
  * - ADC1 em modo Scan (2 canais: canal 6/PA6; canal 9/PB1)
  * - TIM2 como gerador de trigger (TRGO = Update Event)
  * - USART1 para transmissão serial não bloqueante (PB6-TX, PB7-RX)
  *
  * Arquitetura da aplicação:
  *
  *   TIM2 (Update Event)
  *          ↓
  *        TRGO
  *          ↓
  *        ADC1 (2 canais em sequência)
  *          ↓
  *   HAL_ADC_ConvCpltCallback()
  *          ↓
  *   Processamento dos dados
  *          ↓
  *   HAL_UART_Transmit_IT()
  *
  * A CPU permanece livre durante:
  *  - Conversão ADC
  *  - Transmissão UART
  *
  * Caracterizando uma arquitetura orientada a eventos.
  *
  * @author  Wu Shin Ting
  * @date 03/03/2026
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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BAR_WIDTH   40   /**< Largura da barra ASCII */
#define ADC_MAX     4095 /**< Valor máximo do ADC (12 bits) */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* Sempre que uma variável global for modificada dentro de uma ISR ou callback de
 * interrupção e lida em outro contexto (loop principal ou outra função), use volatile
 */
volatile uint16_t adc_x_raw; /**< Valor bruto do eixo X do joystick (PB1 / ADC1_IN9) */
volatile uint16_t adc_y_raw;  /**< Valor bruto do eixo Y do joystick (PA6 / ADC1_IN6) */
volatile uint8_t adc_channel = 9;  /**< Canal ADC atualmente em conversão (começa com PB1) */
uint8_t tx_buffer[100];  /**< buffer de transmissão */
uint8_t uart_tx_ready = 1; /**< flag do estado do usart_tx (0 = HAL_BUSY; 1 = HAL_UART_STATE_READY) */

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
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  /* ===================== Inicialização da Aplicação ===================== */
  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  /* ===================== Inicialização da Aplicação ===================== */
  /**
   * @brief Inicia o ADC em modo não-bloqueante com interrupção.
   *
   * Esta função habilita o conversor ADC e configura o periférico
   * para gerar uma interrupção ao final da conversão.
   *
   * Ela deve ser chamada após MX_ADC1_Init() e antes de se esperar
   * qualquer conversão disparada por software ou por trigger externo
   * (ex: TIM2_TRGO).
   *
   * Ela habilita o ADC (bit ADON); limpa flags de status pendentes (EOC, OVR),
   * habilita a interrupção de fim de conversão (EOCIE); inicia imediatamente
   * a conversão por software; se o modo de trigger externo estiver desabilitado.
   * Se o modo de trigger externo estiver habilitado, o ADC entra em estado
   * "aguardando trigger" e a conversão só começará quando o evento externo
   * ocorrer (ex: Update Event do TIM2).
   *
   * Se o ADC estiver configurado com:
   *   External Trigger Conversion Source = TIM2_TRGO
   *   External Trigger Edge = Rising
   * então:
   *   HAL_ADC_Start_IT() NÃO inicia conversão imediata.
   *
   * Ele apenas prepara o ADC para responder ao próximo evento TRGO
   * gerado pelo TIM2 de acordo com o seguinte fluxo:
   *   HAL_ADC_Start_IT()
   *          ↓
   *   HAL_TIM_Base_Start()
   *          ↓
   *   TIM2 gera Update Event
   *          ↓
   *   TRGO dispara ADC
   *          ↓
   *   Conversão termina
   *          ↓
   *   ADC_IRQHandler()
   *          ↓
   *   HAL_ADC_ConvCpltCallback()
   *
   * @param hadc Ponteiro para estrutura de controle do ADC.
   *
   * @retval HAL_StatusTypeDef
   *         - HAL_OK      : ADC iniciado com sucesso
   *         - HAL_ERROR   : Erro interno
   *         - HAL_BUSY    : ADC já em uso
   *         - HAL_TIMEOUT : Timeout na habilitação
   */
  HAL_ADC_Start_IT(&hadc1);

  /**
   * @brief Inicia o temporizador base TIM2.
   *
   * Esta função da HAL habilita o contador do timer previamente
   * configurado pela função MX_TIM2_Init().
   *
   * Ao ser chamada, o bit CEN (Counter Enable) do registrador CR1
   * é ativado, fazendo com que o timer comece a contar.
   *
   * Se o TIM2 estiver configurado com:
   *  - Prescaler (PSC)
   *  - Auto-reload (ARR)
   *  - Master Output Trigger (TRGO = Update Event)
   *
   * então, a cada estouro (overflow), será gerado um Update Event.
   *
   * Caso o TRGO esteja configurado como "Update Event", esse estouro
   * poderá disparar outros periféricos por hardware, como o ADC,
   * sem necessidade de intervenção da CPU.
   *
   * @note Esta função NÃO habilita interrupções.
   *       Para iniciar o timer com interrupção, utilize:
   *       HAL_TIM_Base_Start_IT().
   *
   * @param htim2 Estrutura de controle do TIM2, contendo toda a
   *              configuração do periférico.
   *
   * @retval HAL_StatusTypeDef
   *         - HAL_OK       : Timer iniciado com sucesso
   *         - HAL_ERROR    : Erro interno
   *         - HAL_BUSY     : Periférico ocupado
   *         - HAL_TIMEOUT  : Timeout interno
   */
   HAL_TIM_Base_Start(&htim2);

  /**
   * @brief Inicializa prefixo do buffer de transmissão.
   *
   * Formato esperado:
   *   "X: [........]  Y: [........]"
   */
   strcpy ((char *)tx_buffer, "\rX: [");


  HAL_ADC_Start_IT(&hadc1);
  /**
   * @brief Inicia o temporizador base TIM2.
   *
   * Esta função da HAL habilita o contador do timer previamente
   * configurado pela função MX_TIM2_Init().
   *
   * Ao ser chamada, o bit CEN (Counter Enable) do registrador CR1
   * é ativado, fazendo com que o timer comece a contar.
   *
   * Se o TIM2 estiver configurado com:
   *  - Prescaler (PSC)
   *  - Auto-reload (ARR)
   *  - Master Output Trigger (TRGO = Update Event)
   *
   * então, a cada estouro (overflow), será gerado um Update Event.
   *
   * Caso o TRGO esteja configurado como "Update Event", esse estouro
   * poderá disparar outros periféricos por hardware, como o ADC,
   * sem necessidade de intervenção da CPU.
   *
   * @note Esta função NÃO habilita interrupções.
   *       Para iniciar o timer com interrupção, utilize:
   *       HAL_TIM_Base_Start_IT().
   *
   * @param htim2 Estrutura de controle do TIM2, contendo toda a
   *              configuração do periférico.
   *
   * @retval HAL_StatusTypeDef
   *         - HAL_OK       : Timer iniciado com sucesso
   *         - HAL_ERROR    : Erro interno
   *         - HAL_BUSY     : Periférico ocupado
   *         - HAL_TIMEOUT  : Timeout interno
   */
   HAL_TIM_Base_Start(&htim2);

  /**
   * @brief Inicializa prefixo do buffer de transmissão.
   *
   * Formato esperado:
   *   "X: [........]  Y: [........]"
   */
   strcpy ((char *)tx_buffer, "\rX: [");

  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
      /**
       * @brief Verifica se a UART está pronta para nova transmissão.
      *
      * A flag uart_tx_ready é:
      *   - Zerada antes de iniciar transmissão
      *   - Setada no HAL_UART_TxCpltCallback()
      *
      * Isso garante operação não bloqueante e sincronizada.
      */
	  if (uart_tx_ready) {
          /**
           * @brief Converte valores ADC em posição de barra.
           *
           * Escala o valor bruto do ADC para a largura da barra ASCII.
           */
			uint8_t bar_x_pos = (adc_x_raw * BAR_WIDTH) / ADC_MAX;
			uint8_t bar_y_pos = (adc_y_raw * BAR_WIDTH) / ADC_MAX;

			uint8_t i;
          /**
           * ================= Construção da Barra X =================
           */
			for (i = 0; i < BAR_WIDTH; i++)
				tx_buffer[5+i] = (i == bar_x_pos ? 'o' : ' ');

			tx_buffer[5+i] = '\0';
			strcat ((char *)tx_buffer, "]  Y: [");

          /**
           * ================= Construção da Barra Y =================
           *
           * Offset fixo baseado no layout da string.
           */
			for (i = 0; i < BAR_WIDTH; i++)
				tx_buffer[52+i] = (i == bar_y_pos ? 'o' : ' ');

			tx_buffer[52+i] = '\0';
			strcat ((char *)tx_buffer, "]");

          /**
           * @brief Transmissão não bloqueante via interrupção.
           *
           * Funcionamento interno da HAL_UART_Transmit_IT():
           *
           *  1. Habilita interrupção TXE (TXEIE no CR1).
           *  2. Carrega primeiro byte no registrador DR.
           *  3. A cada flag TXE, ISR envia próximo byte.
           *  4. Ao finalizar buffer, desabilita TXEIE.
           *  5. Quando TC é detectado, chama:
           *       HAL_UART_TxCpltCallback()
           *
           * Vantagem:
           *  - CPU permanece livre durante transmissão.
           *  - Arquitetura totalmente não bloqueante.
           */
			HAL_UART_Transmit_IT(&huart1, tx_buffer, strlen((char *)tx_buffer)+1);

          /**
           * @brief Bloqueia nova transmissão até término da atual.
           */
			uart_tx_ready = 0;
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
/**
 * @brief Callback executado ao final de uma conversão ADC.
 *
 * @details
 * Esta função é chamada automaticamente pela HAL dentro de:
 *
 *     ADC_IRQHandler() → HAL_ADC_IRQHandler() → HAL_ADC_ConvCpltCallback()
 *
 * Neste projeto, o ADC1 está configurado em modo de varredura (Scan Mode)
 * com dois canais alternados (Canal 9 e Canal 6).
 *
 * O ADC do STM32F411 possui apenas UM registrador de dados, ADCx->DR. Isso significa que:
 *  - cada conversão sobrescreve o valor anterior no registrador DR.
 *  - não existem registradores separados por Rank.
 *
 * Portanto, ao utilizar Scan Mode sem DMA, é necessário configurar
 *    hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
 * e tratar cada conversão individualmente.
 *
 * Se fosse utilizado ADC_EOC_SEQ_CONV, a interrupção ocorreria apenas ao final da sequência
 * completa, e o registrador DR conteria apenas o último valor convertido,
 * impossibilitando a leitura correta dos canais anteriores.
 *
 * Como não é usado DMA, é configurada uma interrupção após cada conversão individual
 * (Single Conversion EOC) e é utilizada a variável de controle, adc_channel, para identificar
 * o canal. A cada interrupção, lê-se o valor presente em DR, armazena-o no canal correspondente
 * e o canal esperado é alternado. Dessa forma, garantimos que cada conversão seja capturada
 * antes que o registrador DR seja sobrescrito pela próxima.
 *
 * @param hadc Ponteiro para a estrutura do ADC que gerou a interrupção.
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
	if(hadc->Instance == ADC1)
	{
		if (adc_channel == 9) {
			/**
			 * @brief Lê valor convertido do Rank 1 (Canal 9).
			 *
			 * Primeira leitura do registrador DR após término
			 * da sequência de conversões.
			 */
			adc_x_raw = HAL_ADC_GetValue(hadc);

			adc_channel = 6;
		} else {
			/**
			 * @brief Lê valor convertido do Rank 2 (Canal 6).
			 *
			 * Segunda leitura do registrador DR.
			 * Corresponde ao segundo canal configurado na sequência.
			 */
			adc_y_raw = HAL_ADC_GetValue(hadc);

			adc_channel = 9;
		}
	}
}

/**
 * @brief Callback de conclusão de transmissão UART (modo interrupção).
 *
 * Esta função é chamada automaticamente pela HAL quando uma transmissão
 * iniciada por HAL_UART_Transmit_IT() é concluída (modo não bloqueante).
 *
 * Fluxo típico:
 *   1. Aplicação chama HAL_UART_Transmit_IT().
 *   2. A HAL transmite os dados via interrupção.
 *   3. Ao finalizar o envio do último byte, a HAL:
 *        - Restaura o estado interno para HAL_UART_STATE_READY
 *        - Invoca este callback
 *
 * Nesta implementação:
 *   - Verifica se a interrupção pertence à USART1.
 *   - Reinicializa o buffer de transmissão com o prefixo padrão.
 *   - Sinaliza que o sistema está pronto para o próximo "bloco"
 *     de transmissão não bloqueante.
 *
 * @param huart Ponteiro para a estrutura UART_HandleTypeDef associada
 *              à UART que gerou a interrupção.
 *
 * @note
 * Este callback executa em contexto de interrupção.
 * Portanto:
 *   - Deve ser rápido.
 *   - Não deve conter delays.
 *   - Não deve chamar funções bloqueantes.
 *   - Não deve iniciar transmissões longas diretamente.
 *
 * @note
 * A flag uart_tx_ready atua como mecanismo de sincronização entre
 * a ISR e o código principal (main loop), permitindo que o próximo
 * bloco de dados seja preparado e transmitido somente quando a UART
 * estiver realmente livre (HAL_UART_STATE_READY).
 *
 * @warning
 * A função strcpy() é utilizada aqui por simplicidade. Entretanto:
 *   - Deve-se garantir que tx_buffer seja suficientemente grande.
 *   - O buffer não pode estar em uso por DMA ou outra transmissão.
 *   - O acesso concorrente ao buffer deve ser protegido se houver
 *     uso em múltiplos contextos.
 *
 * @attention
 * Em arquiteturas com otimização agressiva, recomenda-se que
 * uart_tx_ready seja declarada como "volatile", pois é modificada
 * dentro de uma ISR e lida no contexto principal.
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        /**
         * Reinicializa o buffer de saída para o terminal.
         * Prepara o prefixo do próximo pacote de dados.
         */
        strcpy((char *)tx_buffer, "\rX: [");

        /**
         * Indica ao sistema que a UART está pronta para
         * iniciar a próxima transmissão em modo não bloqueante.
         */
        uart_tx_ready = 1;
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
