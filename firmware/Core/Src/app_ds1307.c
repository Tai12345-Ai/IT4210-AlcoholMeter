/**
 * @file    app_ds1307.c
 * @brief   Driver DS1307 (xem app_ds1307.h).
 *
 *  Thanh ghi 0x00..0x06 (BCD): giây (bit7 = CH, dừng dao động), phút, giờ (bit6 = 12h),
 *  thứ, ngày, tháng, năm (00..99). 0x08..0x3F là 56 byte NVRAM có pin nuôi.
 */
#include "app_ds1307.h"
#include "app_datetime.h"
#include "main.h"
#include <stdio.h>

#define DS1307_ADDR   (0x68u << 1)
#define I2C_TIMEOUT   10u     /* ms – ngắn để không làm giật giao diện */

static I2C_HandleTypeDef *s_i2c;

int DS1307_Init(void *hi2c)
{
  s_i2c = (I2C_HandleTypeDef *)hi2c;
  if (HAL_I2C_IsDeviceReady(s_i2c, DS1307_ADDR, 3, I2C_TIMEOUT) != HAL_OK) return -1;

  uint8_t sec;
  if (HAL_I2C_Mem_Read(s_i2c, DS1307_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, &sec, 1, I2C_TIMEOUT) != HAL_OK)
    return -1;
  if (sec & 0x80u) {                    /* CH = 1: dao động đang dừng -> bật lên */
    sec &= 0x7Fu;
    HAL_I2C_Mem_Write(s_i2c, DS1307_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, &sec, 1, I2C_TIMEOUT);
  }
  return 0;
}

int DS1307_GetTime(DateTime_t *t)
{
  uint8_t r[7];
  if (!s_i2c) return -1;
  if (HAL_I2C_Mem_Read(s_i2c, DS1307_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, r, 7, I2C_TIMEOUT) != HAL_OK)
    return -1;

  t->sec = Bcd2Bin(r[0] & 0x7Fu);
  t->min = Bcd2Bin(r[1] & 0x7Fu);
  if (r[2] & 0x40u) {                   /* chế độ 12 h: bit5 = PM */
    uint8_t h = Bcd2Bin(r[2] & 0x1Fu) % 12u;
    t->hour = (uint8_t)(h + ((r[2] & 0x20u) ? 12u : 0u));
  } else {
    t->hour = Bcd2Bin(r[2] & 0x3Fu);
  }
  t->dow   = r[3] & 0x07u;
  t->day   = Bcd2Bin(r[4] & 0x3Fu);
  t->month = Bcd2Bin(r[5] & 0x1Fu);
  t->year  = (uint16_t)(2000u + Bcd2Bin(r[6]));
  return 0;
}

int DS1307_SetTime(const DateTime_t *t)
{
  uint8_t r[7] = {
    (uint8_t)(Bin2Bcd(t->sec) & 0x7Fu),  /* CH = 0: chạy */
    Bin2Bcd(t->min),
    (uint8_t)(Bin2Bcd(t->hour) & 0x3Fu), /* 24 h */
    t->dow ? t->dow : 1u,
    Bin2Bcd(t->day),
    Bin2Bcd(t->month),
    Bin2Bcd((uint8_t)(t->year % 100u)),
  };
  if (!s_i2c) return -1;
  return (HAL_I2C_Mem_Write(s_i2c, DS1307_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, r, 7, I2C_TIMEOUT) == HAL_OK) ? 0 : -1;
}

void DS1307_FormatNow(char *buf, size_t n, DateTime_t *outOrNull)
{
  DateTime_t t;
  if (DS1307_GetTime(&t) == 0) {
    DateTime_Format(buf, n, &t);
    if (outOrNull) *outOrNull = t;
  } else {
    snprintf(buf, n, "--:--:-- (RTC lỗi)");
  }
}
