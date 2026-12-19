/**
 * @file    app_history.h
 * @brief   Lịch sử 3 lượt đo gần nhất (buffer vòng trong RAM).
 */
#ifndef APP_HISTORY_H
#define APP_HISTORY_H

#include <stddef.h>
#include "app_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HISTORY_SIZE 3

void History_Clear(void);
/** @brief Thêm bản ghi; khi đầy thì ghi đè bản cũ nhất. */
void History_Push(const Record_t *r);
/** @brief Số bản ghi hiện có (0..3). */
int  History_Count(void);
/** @brief Lấy bản ghi thứ i, i = 0 là MỚI NHẤT. Trả về NULL nếu không có. */
const Record_t *History_Get(int i);
/** @brief Dòng hiển thị: "HH:MM DD/MM  Tên  0.123 mg/L  M1". */
void History_FormatLine(char *buf, size_t n, const Record_t *r);

#ifdef __cplusplus
}
#endif
#endif /* APP_HISTORY_H */
