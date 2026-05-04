/**
 ******************************************************************************
 * @file           : ws2812_spi.c
 * @author		   : Wu Shin - Ting
 * @date 		   : 7/3/2026
 * @brief          : Definição das funções para controle de LEDs WS2812 via interface HAL
 ******************************************************************************
 * @note Este código foi desenvolvido para fins didáticos. Uma reimplementação do neopixel_mosi,
 * 		migrando da interface CMSIS para a HAL.
 *
 * @warning Certifique-se de configurar corretamente o clock do sistema.
 *
 ******************************************************************************
 */
#include <string.h>
#include <spi.h>
#include <dma.h>
#include "ws2812_spi.h"
#include "ws2812_color.h"

/**
 * @brief Largura do pulso que representa '0'
 */
#define WS2812_0  0b11000000

/**
 * @brief Largura do pulso que representa '1'
 */
#define WS2812_1  0b11111100


/**
 * @brief Retorna o valor de PWM correspondente ao bit lógico '1' do protocolo WS2812.
 *
 * Este valor define o duty-cycle necessário para representar um bit '1'
 * na temporização do WS2812, conforme especificação do dispositivo
 * (https://www.superlightingled.com/PDF/WS2818.pdf).
 *
 * @return Valor de comparação (CCR) para PWM representando bit '1'.
 */
uint8_t pwm_1(void)
{
    return WS2812_1;
}

/**
 * @brief Retorna o valor de PWM correspondente ao bit lógico '0' do protocolo WS2812.
 *
 * Este valor define o duty-cycle necessário para representar um bit '0'
 * na temporização do WS2812, conforme especificação do dispositivo
 * (https://www.superlightingled.com/PDF/WS2818.pdf).
 *
 * @return Valor de comparação (CCR) para PWM representando bit '0'.
 */
uint8_t pwm_0(void)
{
    return WS2812_0;
}

/**
 * @brief flag indicadora do estado de transferência spi via dma
 */
volatile uint8_t spi_dma_busy = 0;

/**
  * @brief Callback de conclusão de transmissão SPI via DMA.
  *
  * Esta função é chamada automaticamente pela HAL ao término de uma
  * transferência SPI iniciada com @c HAL_SPI_Transmit_DMA().
  *
  * @param hspi Ponteiro para a estrutura SPI.
  *
  * @retval None
  *
  * @details
  * - Verifica se a interrupção corresponde ao periférico SPI5.
  * - Libera o estado de ocupação do DMA, sinalizando que uma nova
  *   transmissão pode ser iniciada.
  *
  * Este mecanismo implementa uma forma simples de sincronização entre
  * código principal e periférico, baseada em flag global.
  *
  * @note
  * - Executa em contexto de interrupção.
  * - Deve ser rápida e não bloqueante.
  * - Pode ser substituída por mecanismos RTOS (event flags) para
  *   maior robustez em sistemas concorrentes.
  */
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi){
    if (hspi->Instance == SPI5)
    {
        spi_dma_busy = 0;
    }
}

/**
  * @brief Inicia a transmissão de dados para NeoPixel via SPI utilizando DMA.
  *
  * @param dma_buffer Ponteiro para o buffer contendo os dados codificados
  *        no formato compatível com o protocolo WS2812.
  * @param DataLength Número de elementos a serem transmitidos.
  *
  * @retval ws2812_status_t
  * - @c WS2812_OK em caso de sucesso
  * - @c WS2812_ERRO em caso de falha na inicialização da transmissão
  *
  * @details
  * Esta função:
  * - marca o periférico como ocupado (@c spi_dma_busy = 1)
  * - inicia uma transmissão SPI em modo DMA
  * - retorna imediatamente (operação não bloqueante)
  *
  * A conclusão da transmissão é sinalizada posteriormente pelo callback
  * @ref HAL_SPI_TxCpltCallback.
  *
  * Fluxo:
  * @code
  * chamada → inicia DMA → retorno imediato → ISR → callback → libera flag
  * @endcode
  *
  * @note
  * - A função não aguarda o término da transmissão.
  * - O buffer deve permanecer válido até o fim da operação.
  *
  * @note
  * - A biblioteca HAL não cobre explicitamente todas as possíveis combinações
  *   de transferência via DMA entre periféricos e memória. Em muitos casos,
  *   funções de alto nível (como @c HAL_SPI_Transmit_DMA) encapsulam apenas
  *   os cenários mais comuns.
  * - Para aplicações mais avançadas ou não convencionais, pode ser necessário
  *   configurar e iniciar o DMA diretamente (ex: @c HAL_DMA_Start_IT) e
  *   gerenciar manualmente os callbacks e a integração com o periférico.
  *
  * @warning
  * - Não iniciar nova transmissão enquanto @c spi_dma_busy estiver ativo.
  */
ws2812_status_t ws2812_spi5_dma_show(uint8_t *dma_buffer, uint32_t DataLength)
{
    spi_dma_busy = 1;

    HAL_StatusTypeDef status = HAL_SPI_Transmit_DMA (
        &hspi5,
        dma_buffer,
        DataLength
    );

    if (status != HAL_OK) return WS2812_ERRO;

    return WS2812_OK;
}

/**
  * @brief Atualiza a cadeia de LEDs NeoPixel (WS2812) via SPI + DMA.
  *
  * @retval ws2812_status_t
  * - @c WS2812_OK em caso de sucesso
  * - Código de erro propagado de funções internas
  *
  * @details
  * Esta função implementa o envio completo de um frame para os LEDs:
  *
  * 1. Obtém o buffer de dados codificados (@c ws2812_get_dma_buffer)
  * 2. Calcula o tamanho total da transmissão:
  *    - 24 bits por LED
  *    - Slots adicionais para reset (@c WS2812_RESET_SLOTS)
  * 3. Inicia a transmissão via DMA
  * 4. Aguarda a conclusão da transferência
  *
  * A espera é realizada por meio de polling da variável global
  * @c spi_dma_busy, que é atualizada no callback de término.
  *
  * @code
  * prepare buffer → start DMA → wait → return
  * @endcode
  *
  * @note
  * - Esta função é bloqueante (busy-wait).
  * - Simples de usar, porém menos eficiente em sistemas com RTOS.
  *
  * @warning
  * - O uso de polling pode desperdiçar CPU.
  * - Em sistemas RTOS, recomenda-se substituir por:
  *   - event flags
  *   - semáforos
  *
  * @see ws2812_spi5_dma_show
  * @see HAL_SPI_TxCpltCallback
  */
ws2812_status_t ws2812_spi_show (void)
{
    ws2812_status_t estado;

    uint8_t * address = ws2812_get_dma_buffer();
    uint32_t led_count = ws2812_get_led_count();

    estado = ws2812_spi5_dma_show(
        address,
        led_count * 24 + WS2812_RESET_SLOTS
    );

    if (estado != WS2812_OK) return estado;

    while (spi_dma_busy);

    return WS2812_OK;
}
