/**
 * @file    app_fmt.c
 * @brief   Định dạng số thực / UID / UTF-8 không dùng printf("%f").
 */
#include "app_fmt.h"
#include <stdio.h>
#include <string.h>

int Fmt_Fixed(char *buf, size_t n, float v, int decimals)
{
  static const int32_t pow10[] = {1, 10, 100, 1000, 10000};
  if (decimals < 0) decimals = 0;
  if (decimals > 4) decimals = 4;

  int neg = (v < 0.0f);
  if (neg) v = -v;

  int32_t scale = pow10[decimals];
  int32_t scaled = (int32_t)(v * (float)scale + 0.5f); /* làm tròn */
  int32_t ip = scaled / scale;
  int32_t fp = scaled % scale;

  if (decimals == 0)
    return snprintf(buf, n, "%s%ld", neg && scaled ? "-" : "", (long)ip);
  return snprintf(buf, n, "%s%ld.%0*ld", neg && scaled ? "-" : "", (long)ip,
                  decimals, (long)fp);
}

void Fmt_Uid(char *buf, size_t n, const uint8_t uid[4])
{
  snprintf(buf, n, "%02X%02X%02X%02X", uid[0], uid[1], uid[2], uid[3]);
}

void Fmt_Utf8Copy(char *dst, size_t n, const char *src)
{
  if (n == 0) return;
  size_t len = strlen(src);
  if (len >= n) {
    len = n - 1;
    /* Lùi lại nếu đang đứng giữa một ký tự UTF-8 (byte dạng 10xxxxxx) */
    while (len > 0 && (((unsigned char)src[len]) & 0xC0u) == 0x80u)
      len--;
  }
  memcpy(dst, src, len);
  dst[len] = '\0';
}
