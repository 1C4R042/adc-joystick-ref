/**
 * @file conversions.c
 * @author Wu Shin-Ting
 * @date 7/01/2026
 * @brief Rotinas eficientes de conversão numérica e formatação de strings
 *        para sistemas embarcados.
 *
 * Este arquivo declara um conjunto de funções leves e eficientes para
 * conversão de valores numéricos em strings ASCII, evitando o uso de
 * funções pesadas da biblioteca padrão como printf/snprintf.
 *
 * As rotinas aqui definidas são especialmente adequadas para sistemas
 * embarcados baseados em ARM Cortex-M (ex.: STM32), onde o uso de memória
 * Flash, RAM e tempo de execução deve ser minimizado.
 *
 * Funcionalidades disponíveis:
 * - Conversão de inteiros com e sem sinal para string
 * - Conversão de valores reais (float) para string com casas decimais
 *   e arredondamento
 * - Conversão rápida de valores uint8_t para formato de dois dígitos
 * - Formatação de horário no formato HH:MM:SS
 *
 */
#include <stdint.h>

/**
 * @brief Converte um inteiro de 0 a 99 em dois caracteres ASCII.
 *
 * @param value Valor inteiro (0–99).
 * @param str   Ponteiro para buffer de pelo menos 2 bytes.
 */
static inline void u8_to_2digits(uint8_t value, char *str)
{
    str[0] = (value / 10) + '0';
    str[1] = (value % 10) + '0';
}

/**
 * @brief Converte um inteiro com sinal para string decimal.
 *
 * @param[in] value Valor inteiro a ser convertido.
 * @param[out] buf   Buffer onde a string será armazenada.
 *              Deve ter pelo menos 12 bytes (int32_t).
 *
 * @return Ponteiro para o buffer.
 */
char *int32_to_str(int32_t value, char *buf)
{
    char *p = buf;
    uint32_t v;

    /* Trata sinal */
    if (value < 0) {
        *p++ = '-';
        v = (uint32_t)(-value);
    } else {
        v = (uint32_t)value;
    }

    /* Converte dígitos em ordem reversa */
    char *start = p;
    do {
        *p++ = (v % 10U) + '0';
        v /= 10U;
    } while (v);

    /* Inverte a string */
    char *end = p - 1;
    while (start < end) {
        char tmp = *start;
        *start++ = *end;
        *end-- = tmp;
    }

    *p = '\0';
    return buf;
}

/**
 * @brief Converte um valor real em string com d casas decimais e arredondamento.
 *
 * @param[in] value Valor real a ser convertido.
 * @param[in] d     Número de casas decimais.
 * @param[out] buf   Buffer de saída.
 *              Tamanho mínimo recomendado: 16 bytes.
 *
 * @return Ponteiro para o buffer.
 */
char *float_to_str(float value, uint8_t d, char *buf)
{
    char *p = buf;
    int32_t int_part;
    float frac_part;
    uint32_t scale = 1;

    /* Trata sinal */
    if (value < 0.0f) {
        *p++ = '-';
        value = -value;
    }

    /* Parte inteira */
    int_part = (int32_t)value;
    frac_part = value - (float)int_part;

    /* Escala para casas decimais */
    for (uint8_t i = 0; i < d; i++) {
        scale *= 10U;
    }

    /* Arredondamento */
    uint32_t frac_scaled = (uint32_t)(frac_part * scale + 0.5f);

    /* Corrige overflow do arredondamento */
    if (frac_scaled >= scale) {
        frac_scaled = 0;
        int_part++;
    }

    /* Converte parte inteira */
    int32_to_str(int_part, p);

    /* Avança ponteiro até o final da parte inteira */
    while (*p) {
        p++;
    }

    /* Parte decimal */
    if (d > 0) {
        *p++ = '.';

        /* Garante zeros à esquerda */
        uint32_t div = scale / 10U;
        while (div > 0) {
            *p++ = (char)((frac_scaled / div) % 10U + '0');
            div /= 10U;
        }
    }

    *p = '\0';
    return buf;
}

/**
 * @brief Constrói uma string de horário no formato HH:MM:SS.
 *
 * @param hh  Horas   (0–23)
 * @param mm  Minutos (0–59)
 * @param ss  Segundos (0–59)
 * @param buf Buffer de pelo menos 9 bytes.
 */
void format_time_hhmmss(uint8_t hh, uint8_t mm, uint8_t ss, char *buf)
{
    u8_to_2digits(hh, &buf[0]);
    buf[2] = ':';
    u8_to_2digits(mm, &buf[3]);
    buf[5] = ':';
    u8_to_2digits(ss, &buf[6]);
    buf[8] = '\0';
}

