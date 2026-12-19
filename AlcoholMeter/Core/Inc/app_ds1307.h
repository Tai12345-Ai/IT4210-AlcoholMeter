/**
 * @file    app_ds1307.h
 * @brief   Driver DS1307 (RTC) qua I2C3 (PA8 = SCL, PC9 = SDA), địa chỉ 7 bit 0x68.
 *          Bus I2C3 dùng chung với chip cảm ứng STMPE811 (0x41) của kit, nên CHỈ gọi
 *          các hàm này từ GUI_Task (Model::tick) hoặc trước khi bật scheduler.
 */
#ifndef APP_DS1307_H
#define APP_DS1307_H

#include <stddef.h>
#include <stdint.h>
#include "app_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Lưu handle I2C và bật dao động nếu đang dừng (bit CH = 1 khi pin mới lắp).
 * @param  hi2c  Con trỏ tới I2C_HandleTypeDef (truyền &hi2c3). Kiểu void* để header này
 *               không phụ thuộc main.h, include được từ Model.cpp (C++).
 * @return 0 nếu DS1307 trả lời, -1 nếu không thấy thiết bị trên bus.
 */
int DS1307_Init(void *hi2c);

/** @brief Đọc giờ. @return 0 nếu thành công. */
int DS1307_GetTime(DateTime_t *t);

/** @brief Đặt giờ (chế độ 24 h). @return 0 nếu thành công. */
int DS1307_SetTime(const DateTime_t *t);

/** @brief Đọc giờ và in "HH:MM:SS DD/MM/YYYY"; lỗi thì in "--:--:--". */
void DS1307_FormatNow(char *buf, size_t n, DateTime_t *outOrNull);

#ifdef __cplusplus
}
#endif
#endif /* APP_DS1307_H */
