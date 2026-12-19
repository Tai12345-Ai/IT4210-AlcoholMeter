/**
 * @file    app_fmt.h
 * @brief   Định dạng số thực / chuỗi UTF-8 mà KHÔNG cần printf hỗ trợ float
 *          (newlib-nano mặc định không in được %f).
 */
#ifndef APP_FMT_H
#define APP_FMT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Ghi số thực v với đúng @p decimals chữ số thập phân vào buf.
 * @param  buf      Bộ đệm đích
 * @param  n        Kích thước bộ đệm (byte)
 * @param  v        Giá trị
 * @param  decimals Số chữ số sau dấu chấm (0..4)
 * @return Số ký tự đã ghi (như snprintf)
 */
int Fmt_Fixed(char *buf, size_t n, float v, int decimals);

/** @brief In UID 4 byte dạng hex in hoa, ví dụ "A3F21C09". buf cần >= 9 byte. */
void Fmt_Uid(char *buf, size_t n, const uint8_t uid[4]);

/**
 * @brief  Sao chép chuỗi UTF-8 nhưng không cắt giữa một ký tự nhiều byte.
 * @param  dst      Đích (luôn được kết thúc bằng '\0')
 * @param  n        Kích thước đích (byte)
 * @param  src      Nguồn UTF-8
 */
void Fmt_Utf8Copy(char *dst, size_t n, const char *src);

#ifdef __cplusplus
}
#endif
#endif /* APP_FMT_H */
