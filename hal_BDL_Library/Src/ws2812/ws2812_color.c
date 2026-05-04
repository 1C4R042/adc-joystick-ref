/*
 * @file 	: ws2812_color.c
 * @brief	:
 * @date	: 7/03/2026
 * @author	: Wu Shin Ting
 */

#include <string.h>
#include <ws2812_pwm.h>
#include <ws2812_color.h>

/**
 * @brief Número atual de LEDs ativos na cadeia WS2812.
 *
 * Define quantos LEDs da fita serão considerados na transmissão
 * de dados. Este valor deve ser menor ou igual a WS2812_MAX_LEDS.
 */
static uint32_t led_count;

/**
 * @brief Nível global de brilho aplicado aos LEDs.
 *
 * Valor de 0 a 255 usado para escalar a intensidade das cores
 * antes da transmissão para os LEDs.
 *
 * - 0   : LEDs apagados
 * - 255 : brilho máximo (sem atenuação)
 */
static uint8_t brightness = 255;

/**
 * @brief Buffer de dados usado pela transferência DMA para o timer.
 *
 * Contém a sequência de valores de compare (CCR) que geram o
 * sinal PWM correspondente aos bits do protocolo WS2812.
 *
 * Estrutura do buffer:
 * - WS2812_MAX_LEDS * WS2812_BITS_LED : dados dos LEDs
 * - WS2812_RESET_SLOTS                : período de reset (latch)
 *
 * Cada posição representa um "slot" de aproximadamente 1.25 µs
 * transmitido via PWM pelo timer.
 */
static uint8_t dma_buffer[
    WS2812_MAX_LEDS * WS2812_BITS_LED + WS2812_RESET_SLOTS
];

/**
 * @brief Buffer lógico de pixels.
 *
 * Armazena os valores de cor de cada LED antes de serem convertidos
 * para o formato de transmissão WS2812.
 *
 * Cada elemento contém os componentes de cor (geralmente GRB)
 * de um LED da cadeia.
 */
static ws2812_pixel_t pixel_buffer[WS2812_MAX_LEDS];

/**
 * @brief Inicializa o driver dos LEDs WS2812.
 *
 * Define a quantidade de LEDs na fita, limpa o buffer DMA
 * e inicializa o hardware necessário para a comunicação.
 *
 * @param count Número total de LEDs WS2812.
 */
ws2812_status_t ws2812_color_init(uint32_t count)
{
	if (count > WS2812_MAX_LEDS) return WS2812_EXCEDE_QTDE_SUPORTADA;

    led_count = count;
    memset(dma_buffer, 0, sizeof(dma_buffer));

	return WS2812_OK;
}

uint32_t ws2812_get_led_count (void) {
	return led_count;
}

/**
 * @brief      Retorna o ponteiro para o buffer DMA usado para transmissão de dados aos LEDs WS2812.
 *
 * @details    Esta função fornece acesso direto ao buffer interno de 16 bits (`dma_buffer`)
 *             que é utilizado pelo DMA para enviar os sinais PWM ou SPI para os LEDs.
 *             É útil para preencher ou modificar os dados a serem transmitidos sem copiar o buffer.
 *
 * @return     Ponteiro para o buffer DMA (`uint32_t *`).
 */
uint8_t *ws2812_get_dma_buffer(void) {
    return dma_buffer;
}

/**
 * @brief Define o nível global de brilho dos LEDs.
 *
 * O valor de brilho é aplicado a todos os pixels durante
 * a codificação das cores.
 *
 * @param[in] b Valor do brilho (0–255).
 */
void ws2812_set_brightness(uint8_t b)
{
    brightness = b;
}

/**
 * @brief Codifica um pixel no formato exigido pelo WS2812.
 *
 * Converte os valores RGB em pulsos PWM e grava
 * diretamente no buffer DMA na posição correspondente
 * ao índice do LED.
 *
 * @param[in] idx Índice do LED.
 * @param[in] r Intensidade do vermelho.
 * @param[in] g Intensidade do verde.
 * @param[in] b Intensidade do azul.
 */
static void encode_pixel(uint32_t idx, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t c[3] = {
        (g * brightness) >> 7,
        (r * brightness) >> 7,
        (b * brightness) >> 7
    };

    uint32_t pos = idx * 24;

    for (int k = 0; k < 3; k++)
        for (int i = 7; i >= 0; i--)
            dma_buffer[pos++] = (c[k] & (1 << i)) ? pwm_1() : pwm_0();
}

/**
 * @brief Define a cor de um LED específico.
 *
 * A cor só é aplicada se o índice estiver
 * dentro do número de LEDs configurado no dma_buffer.
 *
 * @param[in] index Índice do LED.
 * @param[in] r Intensidade do vermelho.
 * @param[in] g Intensidade do verde.
 * @param[in] b Intensidade do azul.
 */
void ws2812_set_pixel(uint32_t index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index < led_count)
        encode_pixel(index, r, g, b);
}

/**
 * @brief Preenche todos os LEDs com a mesma cor.
 *
 * Aplica os valores RGB informados a todos
 * os LEDs da fita no dma_buffer.
 *
 * @param[in] r Intensidade do vermelho.
 * @param[in] g Intensidade do verde.
 * @param[in] b Intensidade do azul.
 */
void ws2812_fill(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint32_t i = 0; i < led_count; i++)
        encode_pixel(i, r, g, b);
}

/**
 * @brief Define a cor de uma linha contínua de LEDs.
 *
 * Ajusta a cor dos LEDs do índice inicial até o
 * índice final (inclusive) no dma_buffer.
 *
 * @param[in] s Índice inicial.
 * @param[in] e Índice final.
 * @param[in] r Intensidade do vermelho.
 * @param[in] g Intensidade do verde.
 * @param[in] b Intensidade do azul.
 */
void ws2812_set_pixel_line(uint32_t s, uint32_t e,
                           uint8_t r, uint8_t g, uint8_t b)
{
    for (uint32_t i = s; i <= e; i++)
        ws2812_set_pixel(i, r, g, b);
}

/**
 * @brief  Define um gradiente linear aritmético de cores entre dois LEDs na fita
 * no dma_buffer.
 *
 * Esta função calcula e aplica uma transição suave (interpolação linear) entre
 * uma cor inicial e uma cor final ao longo de um intervalo específico de pixels.
 *
 * @param[in]  s  Índice do pixel inicial (start).
 * @param[in]  e  Índice do pixel final (end).
 * @param[in]  r0 Componente Vermelho (Red) da cor inicial [0-255].
 * @param[in]  g0 Componente Verde (Green) da cor inicial [0-255].
 * @param[in]  b0 Componente Azul (Blue) da cor inicial [0-255].
 * @param[in]  r1 Componente Vermelho (Red) da cor final [0-255].
 * @param[in]  g1 Componente Verde (Green) da cor final [0-255].
 * @param[in]  b1 Componente Azul (Blue) da cor final [0-255].
 * @return None
 *
 * @note   A função utiliza aritmética de inteiros. A fórmula para cada canal é:
 * $C_{i} = C_{0} + \frac{(C_{1} - C_{0}) \times i}{len}$
 *
 * @warning Certifique-se de que o índice final @p e seja maior que o inicial @p s
 * para evitar divisão por zero ou comportamentos inesperados.
 */
void ws2812_set_pixel_line_gradient(uint32_t s, uint32_t e,
                                    uint8_t r0, uint8_t g0, uint8_t b0,
                                    uint8_t r1, uint8_t g1, uint8_t b1)
{
    uint32_t len = e - s;
    for (uint32_t i = 0; i <= len; i++)
    {
        ws2812_set_pixel(
            s + i,
            r0 + (r1 - r0) * i / len,
            g0 + (g1 - g0) * i / len,
            b0 + (b1 - b0) * i / len
        );
    }
}

/**
 * @brief Rotaciona os pixels para a esquerda no buffer lógico.
 *
 * Esta função desloca os valores RGB armazenados em `pixel_buffer`
 * para a esquerda, realizando uma rotação circular.
 *
 * @param[in] n Número de posições a rotacionar.
 *              Se n == 0, assume-se o valor padrão 1.
 *
 * @note Esta função **não atualiza diretamente os LEDs** (dma_buffer).
 *       Após a rotação, é necessário chamar
 *       @ref ws2812_update_buffer() para converter os valores RGB
 *       do buffer lógico em pulsos PWM correspondentes aos bits
 *       '0' e '1' do protocolo WS2812.
 *
 * @note Para que a alteração seja visível nos LEDs, a sequência
 *       completa deve ser:
 *       - ws2812_update_buffer()
 *       - ws2812_show(HW)
 */
void ws2812_rotate_left(uint32_t n)
{
    if (n == 0) n = 1;
    if (n >= led_count) n %= led_count;

    ws2812_pixel_t temp[n];

    for (uint32_t i = 0; i < n; i++)
        temp[i] = pixel_buffer[i];

    for (uint32_t i = 0; i < led_count - n; i++)
        pixel_buffer[i] = pixel_buffer[i + n];

    for (uint32_t i = 0; i < n; i++)
        pixel_buffer[led_count - n + i] = temp[i];
}

/**
 * @brief Rotaciona os pixels para a direita no buffer lógico.
 *
 * @param[in] n Número de posições (default = 1 se n == 0)
 *
 * @note Esta função **não atualiza diretamente os LEDs** (dma_buffer).
 *       Após a rotação, é necessário chamar
 *       @ref ws2812_update_buffer() para converter os valores RGB
 *       do buffer lógico em pulsos PWM correspondentes aos bits
 *       '0' e '1' do protocolo WS2812.
 *
 * @note Para que a alteração seja visível nos LEDs, a sequência
 *       completa deve ser:
 *       - ws2812_update_buffer()
 *       - ws2812_show(HW)
 */
void ws2812_rotate_right(uint32_t n)
{
    if (n == 0) n = 1;
    if (n >= led_count) n %= led_count;

    ws2812_pixel_t temp[n];

    for (uint32_t i = 0; i < n; i++)
        temp[i] = pixel_buffer[led_count - n + i];

    for (int32_t i = led_count - 1; i >= (int32_t)n; i--)
        pixel_buffer[i] = pixel_buffer[i - n];

    for (uint32_t i = 0; i < n; i++)
        pixel_buffer[i] = temp[i];
}

/**
 * @brief Carrega um buffer externo de cores RGB para o buffer lógico interno.
 *
 * Copia as especificações de cor (RGB) de um buffer externo para o
 * buffer lógico utilizado pelo driver WS2812. Caso o número de LEDs
 * informado seja menor que o máximo suportado, os LEDs restantes
 * são automaticamente apagados.
 *
 * @param[in] buffer Ponteiro para o buffer de cores RGB de entrada.
 * @param[in] len    Quantidade de LEDs válidos no buffer.
 *
 * @note Se @p len for maior que WS2812_MAX_LEDS, o valor é truncado
 *       para WS2812_MAX_LEDS.
 *
 * @note Esta função **não atualiza diretamente os LEDs físicos**,
 *       pois apenas modifica o buffer lógico (`pixel_buffer`).
 *       Para que as alterações sejam visíveis, é necessário converter
 *       o buffer lógico em pulsos PWM e transmiti-los aos LEDs.
 *
 * @note A sequência correta para atualização dos LEDs é:
 *       - ws2812_update_buffer()
 *       - ws2812_show(HW)
 *
 */
void ws2812_load_logic_buffer(const ws2812_pixel_t *buffer, uint32_t len)
{
    uint32_t i;

    if (buffer == NULL)
        return;

    if (len > WS2812_MAX_LEDS)
        len = WS2812_MAX_LEDS;

    /* Copia os LEDs válidos */
    for (i = 0; i < len; i++) {
        pixel_buffer[i] = buffer[i];
    }

    /* Apaga os LEDs restantes */
    for (i = len; i < WS2812_MAX_LEDS; i++) {
        pixel_buffer[i].r = 0;
        pixel_buffer[i].g = 0;
        pixel_buffer[i].b = 0;
    }
}

/**
 * @brief Atualiza o dma_buffer a partir do buffer lógico de pixels.
 */
void ws2812_update_buffer(void)
{
    for (uint32_t i = 0; i < led_count; i++)
    {
        encode_pixel(i,
                      pixel_buffer[i].r,
                      pixel_buffer[i].g,
                      pixel_buffer[i].b);
    }
}

/**
 * @brief Preenche o buffer DMA com slots de reset do WS2812.
 *
 * Esta função completa o buffer de transmissão dos LEDs WS2812
 * adicionando uma sequência de "slots de reset" após os dados de cor.
 *
 * Cada slot de reset corresponde a um período PWM com duty-cycle zero,
 * mantendo a linha de dados em nível baixo. A duração total desses slots
 * garante o tempo mínimo exigido pelo protocolo WS2812 (≥ 50 µs) para
 * que os LEDs façam o latch dos dados recebidos e atualizem suas cores.
 *
 * O buffer é preenchido a partir da posição:
 *   led_count * 24
 * até:
 *   led_count * 24 + WS2812_RESET_SLOTS - 1
 *
 * Pressupostos:
 * - Cada LED utiliza 24 bits (formato GRB).
 * - A função pwm_0() retorna o valor de CCR correspondente ao bit lógico 0.
 * - dma_buffer possui tamanho suficiente para acomodar os slots de reset.
 *
 * @note Esta função não inicia a transmissão; ela apenas prepara o buffer.
 */
void ws2812_fill_slots (void) {
	uint32_t i;

	/* Complete com slots de reset para marcar o fim de um "frame" */
	for (i=led_count*24; i<led_count * 24 + WS2812_RESET_SLOTS; i++)
		dma_buffer [i] = 0;
}

/**
 * @brief Converte uma cor HSV para RGB (8 bits por canal).
 *
 * Implementação baseada na biblioteca Adafruit NeoPixel.
 * A conversão usa apenas aritmética inteira (sem ponto flutuante),
 * sendo adequada para microcontroladores.
 *
 * @param[in]  hue Matiz (0–65535)
 * @param[in]  sat Saturação (0–255)
 * @param[in]  val Valor / brilho (0–255)
 * @param[out] r Ponteiro para componente vermelha
 * @param[out] g Ponteiro para componente verde
 * @param[out] b Ponteiro para componente azul
 */
void ws2812_colorHSV(uint8_t hue, uint8_t sat, uint8_t val,
                     uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint8_t rr, gg, bb;

    /* Normaliza hue */
    hue = hue % 65536;

    uint32_t hue2 = ((uint32_t)hue * 1530 + 32768) / 65536;

    if (hue2 < 510) {
        bb = 0;
        if (hue2 < 255) {
            rr = 255;
            gg = hue2;
        } else {
            rr = 510 - hue2;
            gg = 255;
        }
    }
    else if (hue2 < 1020) {
        rr = 0;
        if (hue2 < 765) {
            gg = 255;
            bb = hue2 - 510;
        } else {
            gg = 1020 - hue2;
            bb = 255;
        }
    }
    else if (hue2 < 1530) {
        gg = 0;
        if (hue2 < 1275) {
            rr = hue2 - 1020;
            bb = 255;
        } else {
            rr = 255;
            bb = 1530 - hue2;
        }
    }
    else {
        rr = 255;
        gg = 0;
        bb = 0;
    }

    uint16_t v1 = 1 + val;
    uint16_t s1 = 1 + sat;
    uint16_t s2 = 255 - sat;

    rr = ((((rr * s1) >> 8) + s2) * v1) >> 8;
    gg = ((((gg * s1) >> 8) + s2) * v1) >> 8;
    bb = ((((bb * s1) >> 8) + s2) * v1) >> 8;

    *r = rr;
    *g = gg;
    *b = bb;
}
