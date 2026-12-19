/**
 * @file    app_datetime.c
 * @brief   Tiện ích ngày giờ (xem app_datetime.h).
 */
#include "app_datetime.h"
#include <stdio.h>
#include <string.h>

static uint8_t two(const char *p) { return (uint8_t)((p[0] - '0') * 10 + (p[1] - '0')); }

void DateTime_FromBuild(const char *date, const char *time, DateTime_t *out)
{
  static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  memset(out, 0, sizeof(*out));

  out->month = 1;
  for (int i = 0; i < 12; i++) {
    if (strncmp(date, &months[i * 3], 3) == 0) { out->month = (uint8_t)(i + 1); break; }
  }
  /* Ngày có thể là " 5" (có dấu cách) */
  out->day  = (uint8_t)((date[4] == ' ' ? 0 : (date[4] - '0')) * 10 + (date[5] - '0'));
  out->year = (uint16_t)((date[7] - '0') * 1000 + (date[8] - '0') * 100 +
                         (date[9] - '0') * 10 + (date[10] - '0'));
  out->hour = two(&time[0]);
  out->min  = two(&time[3]);
  out->sec  = two(&time[6]);

  /* Thứ trong tuần (1 = Chủ nhật .. 7 = Thứ bảy), công thức Sakamoto */
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  int y = out->year - (out->month < 3);
  int w = (y + y / 4 - y / 100 + y / 400 + t[out->month - 1] + out->day) % 7; /* 0 = CN */
  out->dow = (uint8_t)(w + 1);
}

void DateTime_Format(char *buf, size_t n, const DateTime_t *t)
{
  snprintf(buf, n, "%02u:%02u:%02u %02u/%02u/%04u", t->hour, t->min, t->sec,
           t->day, t->month, t->year);
}

void DateTime_FormatShort(char *buf, size_t n, const DateTime_t *t)
{
  snprintf(buf, n, "%02u:%02u %02u/%02u", t->hour, t->min, t->day, t->month);
}
