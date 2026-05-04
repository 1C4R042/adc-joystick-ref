/*
 * @file	: ws2812_color.h
 *
 * @date 	: 7/03/2026
 * @author	: Wu Shin-Ting
 */

#ifndef WS2812_COLOR_H_
#define WS2812_COLOR_H_

#define WS2812_MAX_LEDS  25
#define WS2812_BITS_LED  24
#define WS2812_RESET_SLOTS 65

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ws2812_pixel_t;

typedef enum {
    WS2812_PWM = 0,
    WS2812_SPI = 1
} ws2812_encoding_t;

/**
 * @brief Inicializa a quantidade de LEDs na fita, limpa o buffer DMA
 */
ws2812_status_t ws2812_color_init(uint32_t count);

/**
 * @brief Define brilho global (0–255).
 */
void ws2812_set_brightness(uint8_t brightness);

/**
 * @brief Preenche todos os LEDs com uma cor.
 */
void ws2812_fill(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Define um LED individual.
 */
void ws2812_set_pixel(uint32_t index, uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Define uma linha de LEDs com a mesma cor.
 */
void ws2812_set_pixel_line(uint32_t start, uint32_t end,
                           uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Define gradiente linear entre dois LEDs.
 */
void ws2812_set_pixel_line_gradient(uint32_t start, uint32_t end,
                                    uint8_t r0, uint8_t g0, uint8_t b0,
                                    uint8_t r1, uint8_t g1, uint8_t b1);

/**
 * @brief Rotaciona os pixels para a esquerda.
 *
 * @param[in] n Número de posições (default = 1 se n == 0)
 */
void ws2812_rotate_left(uint32_t n);

/**
 * @brief Rotaciona os pixels para a direita.
 *
 * @param[in] n Número de posições (default = 1 se n == 0)
 */
void ws2812_rotate_right(uint32_t n);

/**
 * @brief Tansfere as especificações de cores dos LEDs para buffer lógico
*/
void ws2812_load_logic_buffer(const ws2812_pixel_t *buffer, uint32_t len);

/**
 * @brief Atualiza o dma_buffer a partir do buffer lógico de pixels.
 */
void ws2812_update_buffer(void);

/**
 * @brief Preencha os slots de reset
 */
void ws2812_fill_slots (void);

/**
 * @brief Converte HSV -> RGB
 */
void ws2812_colorHSV(uint8_t hue, uint8_t sat, uint8_t val,
                     uint8_t *r, uint8_t *g, uint8_t *b);

/**
 * @brief Retorna a quantidade de LEDs.
 *
 */
uint32_t ws2812_get_led_count (void);

/**
 * @brief Retorna o ponteiro para dma buffer.
 *
 */
uint8_t *ws2812_get_dma_buffer(void);

#endif /* WS2812_COLOR_H_ */
