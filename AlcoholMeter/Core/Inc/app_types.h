/**
 * @file    app_types.h
 * @brief   Kiểu dữ liệu dùng chung giữa các task (C thuần, include được từ C++/TouchGFX).
 *          main.h phải include file này (USER CODE BEGIN Includes) để CubeMX sinh
 *          được sizeof(AppEvent_t) / sizeof(UiMsg_t) cho các queue.
 */
#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Thời gian thực (đọc từ DS1307). */
typedef struct {
  uint8_t  sec, min, hour;   /* 0-59, 0-59, 0-23 */
  uint8_t  dow;              /* 1-7               */
  uint8_t  day, month;       /* 1-31, 1-12        */
  uint16_t year;             /* 2000-2099         */
} DateTime_t;

/* ---------- Sự kiện gửi vào appEventQueue (Button/Rfid -> App) ---------- */
typedef enum {
  EVT_BTN_SHORT = 0,
  EVT_BTN_LONG,
  EVT_CARD
} AppEventType;

typedef struct {
  AppEventType type;
  uint8_t      uid[4];       /* chỉ dùng với EVT_CARD */
} AppEvent_t;

/* ---------- Bản ghi một lượt đo ---------- */
#define REC_NAME_LEN 40
typedef struct {
  uint8_t    uid[4];
  char       name[REC_NAME_LEN];   /* UTF-8 */
  DateTime_t time;
  float      volt;                 /* Điện áp thô đỉnh của MQ3 (V, đã bù chia áp) */
  float      mgL;                  /* mg/L khí thở  */
  float      mg100;                /* mg/100ml máu  */
  uint8_t    level;                /* 0..3          */
} Record_t;

/* ---------- Thông điệp gửi lên giao diện (App -> GUI, uiQueue) ---------- */
typedef enum {
  UI_UPDATE = 0,      /* Cập nhật nội dung màn hình đang hiện  */
  UI_GOTO_HISTORY,    /* Chuyển sang màn lịch sử                */
  UI_GOTO_MAIN        /* Quay về màn chính                      */
} UiMsgType;

#define UI_LEVEL_NONE 0xFFu    /* Chưa có kết quả đo */
#define UI_HIST_LINES 3
#define UI_HIST_LEN   72

typedef struct {
  UiMsgType type;
  char      status[64];        /* Dòng hướng dẫn / trạng thái (UTF-8)          */
  char      popup[112];         /* Rỗng = ẩn popup                               */
  char      uid[12];           /* "A3F21C09"                                    */
  char      name[REC_NAME_LEN];
  char      levelText[32];
  float     volt;              /* Điện áp thô hiện tại hoặc của kết quả        */
  float     mgL;
  float     mg100;
  uint8_t   level;             /* 0..3 hoặc UI_LEVEL_NONE                       */
  uint8_t   barPercent;        /* 0..100, thanh mức cồn thời gian thực          */
  char      hist[UI_HIST_LINES][UI_HIST_LEN]; /* Lịch sử, mới nhất trước        */
} UiMsg_t;

#ifdef __cplusplus
}
#endif

#endif /* APP_TYPES_H */
