/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file  : main.c
  * @brief : Gera e transmite via UART (PB6) uma representação textual das posições
  *         dos eixos X (PB1) e Y (PA6) do joystick em formato de barra. É uma implementação HAL
  *         do projeto hjoystick_interruptADCUSART.
  * 					HAL_UART_* → modo assíncrono (UART)
  *						HAL_USART_* → modo síncrono (USART com clock)
  *
  * @details:Este código calcula a posição proporcional dos valores analógicos lidos
  * 	(adc_x_raw e adc_y_raw) dentro de uma barra de tamanho fixo (BAR_WIDTH).
  * 	Em seguida, monta uma string no buffer tx_buffer contendo duas barras
  * 	horizontais no formato:
  *
  *   	X: [        o        ]  Y: [     o           ]
  *
  * 	onde o caractere 'o' representa a posição atual do valor convertido
  * 	pelo ADC dentro da faixa definida por ADC_MAX.
  *
  * 	Etapas executadas:
  * 		1. Escalonamento dos valores ADC para o intervalo [0, BAR_WIDTH].
  * 		2. Inserção da estrutura textual inicial usando strcpy().
  * 		3. Preenchimento manual das posições das barras com espaço ou 'o' com strcat().
  * 		4. Finalização da string.
  * 		5. Transmissão assíncrona via HAL_UART_Transmit_IT() e mudança do estado de TX para ocupado.
  * 		6. Aguarda o evento de do fim de transmissão para reinicialização do novo ciclo de transmissão.
  *
  * @note :
  * 	- O buffer tx_buffer deve possuir tamanho suficiente para evitar overflow.
  * 	- A transmissão ocorre em modo interrupção (IT).
  * 	- ADC_MAX representa o valor máximo do conversor (4095 para 12 bits).
  *
  * @warning: O uso de índices fixos (ex.: 5, 52) assume que o layout do
  * 	buffer não será alterado. Mudanças no formato da string exigem
  * 	atualização manual desses offsets.
  *
  * @author : Wu Shin Ting
  * @date 	: 02/03/2026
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
static void MX_NVIC_Init(void);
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
  MX_USART1_UART_Init();
  MX_ADC1_Init();

  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

    /* ===================== Inicialização da Aplicação ===================== */

    /**
     * @brief Inicia a primeira conversão ADC em modo interrupção.
     *
     * O canal inicial (canal 9) foi configurado na inicialização do ADC.
     * A alternância entre canais ocorre dentro do callback
     * HAL_ADC_ConvCpltCallback().
     */
	HAL_ADC_Start_IT(&hadc1);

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
			HAL_UART_Transmit_IT(&huart1, tx_buffer, sizeof(tx_buffer)-1);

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

/**
  * @brief NVIC Configuration.
  * @retval None
  */
static void MX_NVIC_Init(void)
{
  /* ADC_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(ADC_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(ADC_IRQn);
  /* USART1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(USART1_IRQn, 3, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

/* USER CODE BEGIN 4 */
/**
 * @brief Callback de conclusão de conversão do ADC.
 *
 * Esta função é chamada automaticamente pela HAL da
 * STMicroelectronics quando uma conversão ADC termina
 * em modo interrupção.
 *
 * Implementa multiplexação manual entre os canais:
 *  - ADC_CHANNEL_6  (EIXO_Y)
 *  - ADC_CHANNEL_9  (EIXO_X)
 *
 * A cada conversão concluída:
 *  1. Lê o valor convertido.
 *  2. Armazena no eixo correspondente.
 *  3. Reconfigura completamente o ADC para o outro canal.
 *  4. Reinicia a conversão via interrupção.
 *
 * @param hadc Ponteiro para a estrutura ADC_HandleTypeDef
 *             que contém a configuração do ADC.
 *
 * @note
 * É FUNDAMENTAL configurar explicitamente TODOS os campos da estrutura
 * ADC_ChannelConfTypeDef (sConfig) antes de chamar HAL_ADC_ConfigChannel().
 *
 * A HAL NÃO garante que campos não inicializados manterão valores válidos.
 * Qualquer campo não configurado pode:
 *   - Herdar lixo de memória
 *   - Reutilizar configuração anterior de outro canal
 *   - Gerar comportamento indefinido
 *   - Produzir leituras incorretas
 *
 * Mesmo quando se utiliza inicialização {0}, todos os campos relevantes
 * devem ser explicitamente atribuídos para evitar dependência implícita
 * do estado anterior do periférico.
 *
 * Campos críticos que devem sempre ser definidos:
 *
 *  - Channel       → Seleciona o canal físico do ADC.
 *  - Rank          → Define a posição na sequência regular.
 *  - SamplingTime  → Define o tempo de amostragem (impacta precisão).
 *  - Offset        → Compensação digital (mesmo que zero).
 *
 * @warning
 * Nunca reutilize uma estrutura sConfig previamente usada
 * sem reconfigurar todos os seus campos.
 *
 * @warning
 * Esta função executa dentro de contexto de interrupção.
 * Portanto:
 *   - Deve ser rápida.
 *   - Não deve conter delays.
 *   - Não deve executar código bloqueante.
 *
 * @attention
 * A reconfiguração dinâmica de canal dentro do callback é segura,
 * porém adiciona overhead de configuração a cada amostra.
 * Para aplicações de alta taxa de amostragem, considere utilizar
 * modo Scan com múltiplos ranks ao invés de alternância manual.
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == ADC1)
    {
        uint16_t value = HAL_ADC_GetValue(hadc);  /**< Lê o valor convertido */

        /* Alterna entre os canais 6 (EIXO_Y) e 9 (EIXO_X) */
        if(adc_channel == 6)
        {
            adc_y_raw = value;

            /**
             * @brief Configuração do próximo canal: ADC_CHANNEL_9
             *
             * IMPORTANTE:
             * A estrutura é inicializada com zero para evitar lixo de memória.
             * Em seguida, TODOS os campos relevantes são explicitamente definidos.
             */
            ADC_ChannelConfTypeDef sConfig = {0};

            sConfig.Channel      = ADC_CHANNEL_9;               /**< Seleção do canal físico */
            sConfig.Rank         = 1;                           /**< Rank 1 na sequência regular */
            sConfig.SamplingTime = ADC_SAMPLETIME_112CYCLES;    /**< Tempo de amostragem */
            sConfig.Offset       = 0;                           /**< Offset digital */

            HAL_ADC_ConfigChannel(hadc, &sConfig);

            adc_channel = 9;
        }
        else
        {
            adc_x_raw = value;

            /**
             * @brief Configuração do próximo canal: ADC_CHANNEL_6
             *
             * Todos os campos da estrutura são explicitamente configurados
             * para garantir previsibilidade do hardware.
             */
            ADC_ChannelConfTypeDef sConfig = {0};

            sConfig.Channel      = ADC_CHANNEL_6;
            sConfig.Rank         = 1;
            sConfig.SamplingTime = ADC_SAMPLETIME_112CYCLES;
            sConfig.Offset       = 0;

            HAL_ADC_ConfigChannel(hadc, &sConfig);

            adc_channel = 6;
        }

        /**< Reinicia a conversão em modo interrupção */
        HAL_ADC_Start_IT(hadc);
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
