/**
 * @file    app_datetime.h
 * @brief   Tiện ích ngày giờ: BCD (định dạng thanh ghi DS1307), giờ biên dịch, in chuỗi.
 */
#ifndef APP_DATETIME_H
#define APP_DATETIME_H

#include <stddef.h>
#include <stdint.h>
#include "app_types.h"

#ifdef __cplusplus
extern "C" {
#endif

static inline uint8_t Bcd2Bin(uint8_t v) { return (uint8_t)((v >> 4) * 10u + (v & 0x0Fu)); }
static inline uint8_t Bin2Bcd(uint8_t v) { return (uint8_t)(((v / 10u) << 4) | (v % 10u)); }

/** @brief Tách __DATE__ ("Dec 12 2026") và __TIME__ ("08:30:00") thành DateTime_t. */
void DateTime_FromBuild(const char *date, const char *time, DateTime_t *out);

/** @brief "HH:MM:SS DD/MM/YYYY" (cần buf >= 20 byte). */
void DateTime_Format(char *buf, size_t n, const DateTime_t *t);

/** @brief "HH:MM DD/MM" (cần buf >= 12 byte), dùng cho dòng lịch sử. */
void DateTime_FormatShort(char *buf, size_t n, const DateTime_t *t);

#ifdef __cplusplus
}
#endif
#endif /* APP_DATETIME_H */
