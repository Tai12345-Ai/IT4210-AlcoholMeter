/**
 * @file    app_fsm.h
 * @brief   Máy trạng thái của máy đo nồng độ cồn.
 *
 *  WARMUP ──hết giờ──► IDLE ──quẹt thẻ──► CARD_OK ──B1 (dưới ngưỡng thấp)──► MEASURING
 *                        ▲                    ▲                                  │ hết 10 s
 *                        └──hết 10 s── RESULT ◄──────────────────────────────────┘
 *  Giữ B1 3 s (trừ khi đang đo): bật/tắt màn lịch sử.
 *
 *  Module này KHÔNG gọi HAL/FreeRTOS: nhận sự kiện + thời gian + điện áp, trả về
 *  cờ hành động (ACT_*). AppTask (app_tasks.c) thực hiện các hành động đó.
 *  Nhờ vậy có thể kiểm thử trên PC (tests/host).
 */
#ifndef APP_FSM_H
#define APP_FSM_H

#include <stdbool.h>
#include <stdint.h>
#include "app_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  ST_WARMUP = 0,
  ST_IDLE,
  ST_CARD_OK,
  ST_MEASURING,
  ST_RESULT
} FsmState;

/* Cờ hành động trả về cho AppTask */
#define ACT_NONE          0x00u
#define ACT_UI            0x01u  /* Cần gửi cập nhật giao diện      */
#define ACT_START_PEAK    0x02u  /* Bắt đầu lấy giá trị đỉnh của MQ3 */
#define ACT_RESULT        0x04u  /* Có kết quả mới trong fsm->result  */
#define ACT_GOTO_HISTORY  0x08u
#define ACT_GOTO_MAIN     0x10u

typedef struct {
  FsmState state;
  bool     viewHistory;
  uint32_t tState;            /* Thời điểm vào trạng thái hiện tại (ms) */
  uint32_t warmupMs;

  char     popup[112];         /* Rỗng = không có cảnh báo */
  uint32_t tPopup;

  bool     hasUser;
  uint8_t  uid[4];
  char     name[REC_NAME_LEN];

  float    vClean;            /* Điện áp nền trong không khí sạch (V) */
  float    r0;                /* kOhm */
  float    vLow;              /* Ngưỡng thấp (V) */

  bool     hasResult;
  Record_t result;            /* time do AppTask điền từ DS1307 */
} Fsm_t;

/**
 * @brief  Khởi tạo.
 * @param  now       Thời điểm hiện tại (ms)
 * @param  warmupMs  Thời gian làm nóng (WARMUP_MS; truyền 0 khi debug để bỏ qua)
 */
void Fsm_Init(Fsm_t *f, uint32_t now, uint32_t warmupMs);

/**
 * @brief  Xử lý một sự kiện từ appEventQueue.
 * @param  vNow  Điện áp MQ3 hiện tại (V)
 * @return Tổ hợp cờ ACT_*
 */
uint32_t Fsm_OnEvent(Fsm_t *f, const AppEvent_t *e, uint32_t now, float vNow);

/**
 * @brief  Gọi định kỳ (mỗi ~50 ms) để xử lý hết giờ.
 * @param  vPeak Điện áp đỉnh từ lúc ACT_START_PEAK
 * @return Tổ hợp cờ ACT_*
 */
uint32_t Fsm_OnTick(Fsm_t *f, uint32_t now, float vNow, float vPeak);

/** @brief Điền nội dung giao diện (UI_UPDATE) từ trạng thái hiện tại + lịch sử. */
void Fsm_BuildUi(const Fsm_t *f, uint32_t now, float vNow, UiMsg_t *out);

/** @brief Tên trạng thái để in log. */
const char *Fsm_StateName(FsmState s);

#ifdef __cplusplus
}
#endif
#endif /* APP_FSM_H */
