/*
 * @file ws2812_pwm.h
 * @author Wu Shin-Ting
 * @date 4/1/2026
 * @brief Protótipos das funções e definições de tipos de dados e macros para controle de LEDs WS2812 via interface CMSIS.
 *
 */

#ifndef WS2812_INC_WS2812_H_
#define WS2812_INC_WS2812_H_

#include <stdint.h>

typedef enum {
    WS2812_OK = 0,
    WS2812_EXCEDE_QTDE_SUPORTADA = 1,
	WS2812_ERRO = 2,
	WS2812_ERRO_HAL = 3,
	WS2812_OCUPADO = 4,
	WS2812_LIBERADO = 5,
	WS2812_INVALIDO
} ws2812_status_t;

/**
 * @brief Inicializa o driver WS2812.
 */
ws2812_status_t ws2812_pwm_init(void);

#ifndef NEOPIXEL_BIT
#define NEOPIXEL_BIT
/**
 * @brief Code for bit "1"
 */
uint8_t pwm_1(void);

/**
 * @brief Code for bit "0"
 */
uint8_t pwm_0(void);
#endif

/**
 * @brief Dispara o envio de dados via DMA por interrupção
 *
 */
ws2812_status_t ws2812_tim1ch3_dma_show( uint8_t *dma_buffer, uint32_t DataLength);

/**
 * @brief Envia os dados do buffer nos LEDs WS2812.
 */
ws2812_status_t ws2812_pwm_show(void);

/**
 * @brief Retornar o estado do ws2812_DWA
 */
ws2812_status_t ws2812_pwm_estado ();


#endif /* WS2812_INC_WS2812_H_ */
