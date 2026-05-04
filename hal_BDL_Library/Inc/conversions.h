/**
 * @file conversions.h
 * @author Wu Shin-Ting
 * @date  7/01/2026
 * @brief   Funções utilitárias para conversão numérica e formatação de strings.
 *
 */

#ifndef INCLUDE_CONVERSIONS_H_
#define INCLUDE_CONVERSIONS_H_

char *int32_to_str(int32_t value, char *buf);

char *float_to_str(float value, uint8_t d, char *buf);

void format_time_hhmmss(uint8_t hh, uint8_t mm, uint8_t ss, char *buf);

#endif /* INCLUDE_CONVERSIONS_H_ */
