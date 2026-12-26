/**
 * @file    app_tasks.h
 * @brief   Các task FreeRTOS của ứng dụng + hàm khởi tạo gọi từ main.c.
 *
 *  Trong CubeMX (FREERTOS > Tasks and Queues) khai báo các task với
 *  "Code Generation Option = As external" và Entry Function đúng tên dưới đây.
 *  Queue: appEventQueue (8 x AppEvent_t), uiQueue (4 x UiMsg_t). Mutex: sensorMutex.
 *
 *  Trong main.c:
 *    USER CODE BEGIN 2         ->  App_EarlyInit();   (trước khi bật scheduler)
 *    USER CODE BEGIN RTOS_MUTEX ->  App_RtosInit();
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>
#include <stdint.h>
#include "app_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Khởi tạo phần cứng: RC522, DS1307 (đặt giờ nếu bật), ADC + DMA. Gọi trước osKernelStart. */
void App_EarlyInit(void);

/** @brief Tạo các đối tượng RTOS riêng của ứng dụng (mutex cho log). Gọi sau osKernelInitialize. */
void App_RtosInit(void);

/** @brief In log ra USART1, an toàn khi gọi từ nhiều task (không hỗ trợ %f – dùng Fmt_Fixed). */
void App_Log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/** @brief GUI_Task (Model::tick) cập nhật giờ vừa đọc từ DS1307. */
void App_SetClock(const DateTime_t *t);
/** @brief AppTask lấy giờ gần nhất để gắn vào bản ghi đo. */
void App_GetClock(DateTime_t *t);

/**
 * @brief  Lấy lệnh đặt giờ PC vừa gửi qua USART1 (tools/set_time.ps1).
 *         Gọi trong GUI_Task vì I2C3 chỉ được dùng ở task này.
 * @return true nếu có giờ mới hợp lệ trong *t.
 */
bool App_TakeClockCommand(DateTime_t *t);

/* Entry function của các task (khai báo trong CubeMX, As external) */
void StartSensorTask(void *argument);
void StartButtonTask(void *argument);
void StartRfidTask(void *argument);
void StartAppTask(void *argument);

#ifdef __cplusplus
}
#endif
#endif /* APP_TASKS_H */
