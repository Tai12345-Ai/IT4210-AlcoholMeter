/**
 * @file    app_tasks.c
 * @brief   Các task FreeRTOS (xem app_tasks.h).
 *
 *  Task         Ưu tiên        Stack   Chu kỳ   Việc
 *  SensorTask   AboveNormal    512     50 ms    Trung bình ADC (DMA), lọc, lưu đỉnh
 *  ButtonTask   AboveNormal    256     10 ms    Chống dội, nhấn ngắn / giữ 3 s
 *  AppTask      Normal         512     sự kiện  Máy trạng thái, lịch sử, LED, log
 *  RfidTask     BelowNormal    512     200 ms   Đọc UID qua SPI4
 *  GUI_Task     Normal         (template)       TouchGFX + đọc DS1307 (Model::tick)
 */
#include "app_tasks.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "main.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "app_datetime.h"
#include "app_ds1307.h"
#include "app_fmt.h"
#include "app_fsm.h"
#include "app_history.h"
#include "app_mq3.h"
#include "app_rfid.h"

/* ---- Handle do CubeMX sinh trong main.c (tên = tên khai báo + "Handle") ---- */
extern ADC_HandleTypeDef  hadc1;
extern SPI_HandleTypeDef  hspi4;
extern I2C_HandleTypeDef  hi2c3;
extern UART_HandleTypeDef huart1;
extern osMessageQueueId_t appEventQueueHandle;
extern osMessageQueueId_t uiQueueHandle;
extern osMutexId_t        sensorMutexHandle;

/* LED có sẵn trên kit: LD3 xanh = PG13, LD4 đỏ = PG14 */
#define LED_GREEN_PORT GPIOG
#define LED_GREEN_PIN  GPIO_PIN_13
#define LED_RED_PORT   GPIOG
#define LED_RED_PIN    GPIO_PIN_14

/* ======================================================================== */
/*  Tiện ích                                                                 */
/* ======================================================================== */
static osMutexId_t s_logMutex;

static uint32_t nowMs(void)
{
  uint32_t t = osKernelGetTickCount();
  uint32_t f = osKernelGetTickFreq();
  return (f == 1000u) ? t : (uint32_t)((uint64_t)t * 1000u / f);
}

void App_Log(const char *fmt, ...)
{
  char buf[160];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  if (n <= 0) return;
  if (n >= (int)sizeof buf) n = (int)sizeof buf - 1;

  bool locked = (s_logMutex != NULL && osKernelGetState() == osKernelRunning);
  if (locked) osMutexAcquire(s_logMutex, osWaitForever);
  HAL_UART_Transmit(&huart1, (uint8_t *)buf, (uint16_t)n, 100);
  if (locked) osMutexRelease(s_logMutex);
}

/* ---- Nhận lệnh đặt giờ từ PC: ngắt USART1 gom từng dòng, GUI_Task xử lý ----
 * Ngắt được bật ở đây, KHÔNG bật "USART1 global interrupt" trong CubeMX
 * (nếu bật, CubeMX sinh thêm một USART1_IRQHandler và bị trùng hàm). */
static char s_rxLine[32];
static volatile uint8_t s_rxLen;
static volatile bool s_rxReady;      /* true: s_rxLine thuộc về GUI_Task, ngắt không ghi */

void USART1_IRQHandler(void)
{
  uint32_t sr = USART1->SR;
  if (!(sr & (USART_SR_RXNE | USART_SR_ORE))) return;
  char c = (char)USART1->DR;         /* đọc SR rồi DR: xóa cả RXNE lẫn cờ lỗi */
  if (s_rxReady) return;
  if (c == '\r' || c == '\n') {
    if (s_rxLen > 0) {
      s_rxLine[s_rxLen] = '\0';
      s_rxLen = 0;
      s_rxReady = true;
    }
  } else if (s_rxLen < sizeof s_rxLine - 1u) {
    s_rxLine[s_rxLen++] = c;
  }
}

static void clockCommandInit(void)
{
  SET_BIT(USART1->CR1, USART_CR1_RXNEIE);
  HAL_NVIC_SetPriority(USART1_IRQn, 6, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

bool App_TakeClockCommand(DateTime_t *t)
{
  if (!s_rxReady) return false;
  bool ok = (DateTime_ParseCommand(s_rxLine, t) == 0);
  s_rxReady = false;
  if (!ok) App_Log("[RTC] Lenh sai. Dung: T=YYYY-MM-DD HH:MM:SS\r\n");
  return ok;
}

static DateTime_t s_clock;

void App_SetClock(const DateTime_t *t)
{
  bool running = (osKernelGetState() == osKernelRunning);
  if (running) taskENTER_CRITICAL();
  s_clock = *t;
  if (running) taskEXIT_CRITICAL();
}

void App_GetClock(DateTime_t *t)
{
  bool running = (osKernelGetState() == osKernelRunning);
  if (running) taskENTER_CRITICAL();
  *t = s_clock;
  if (running) taskEXIT_CRITICAL();
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  static const char hdr[] = "\r\n[FATAL] Stack overflow: ";
  const char *name = pcTaskName ? pcTaskName : "?";
  HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_RESET);
  /* Không dùng mutex vì hệ thống đã ở trạng thái lỗi nghiêm trọng */
  HAL_UART_Transmit(&huart1, (uint8_t *)hdr, (uint16_t)(sizeof(hdr) - 1u), 100);
  HAL_UART_Transmit(&huart1, (uint8_t *)name, (uint16_t)strlen(name), 100);
  HAL_UART_Transmit(&huart1, (uint8_t *)"\r\n", 2, 100);
  taskDISABLE_INTERRUPTS();
  for (;;) {}
}

/* ======================================================================== */
/*  Khởi tạo                                                                 */
/* ======================================================================== */
#define ADC_BUF_LEN 64
static volatile uint16_t s_adcBuf[ADC_BUF_LEN];   /* DMA ghi liên tục (Circular) */

void App_EarlyInit(void)
{
  App_Log("\r\n=== May thoi nong do con - nhom pikachu ===\r\n");

  uint8_t ver = RFID_Init(&hspi4);
  App_Log("[RFID] VersionReg=0x%02X %s\r\n", ver,
          (ver == 0x00 || ver == 0xFF) ? "(KHONG thay RC522 - kiem tra day/nguon 3V)" : "(OK)");

  if (DS1307_Init(&hi2c3) == 0) {
#ifdef APP_RTC_SET_FROM_BUILD_TIME
    DateTime_t t;
    DateTime_FromBuild(__DATE__, __TIME__, &t);
    DS1307_SetTime(&t);
    App_Log("[RTC] Da dat gio theo thoi diem bien dich. NHO tat APP_RTC_SET_FROM_BUILD_TIME!\r\n");
#endif
    char s[32];
    DateTime_t t2 = {0};
    if (DS1307_GetTime(&t2) == 0) {
      DateTime_Format(s, sizeof s, &t2);
      App_SetClock(&t2);
      App_Log("[RTC] %s\r\n", s);
    } else {
      App_Log("[RTC] Loi doc gio DS1307\r\n");
    }
  } else {
    App_Log("[RTC] KHONG thay DS1307 tren I2C3 (dia chi 0x68)\r\n");
    /* Chẩn đoán: ai đang trả lời trên I2C3? Module Tiny RTC đúng dây thì EEPROM (0x50)
     * vẫn trả lời kể cả khi DS1307 (0x68) im lặng. */
    for (uint8_t a = 0x08; a < 0x78; a++) {
      if (HAL_I2C_IsDeviceReady(&hi2c3, (uint16_t)(a << 1), 1, 5) == HAL_OK)
        App_Log("[I2C3] co thiet bi 0x%02X\r\n", a);
    }
    App_Log("[I2C3] quet xong\r\n");
  }

  if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)(uintptr_t)s_adcBuf, ADC_BUF_LEN) != HAL_OK) {
    App_Log("[MQ3] Loi khoi dong ADC DMA\r\n");
  } else if (hadc1.DMA_Handle != NULL) {
    __HAL_DMA_DISABLE_IT(hadc1.DMA_Handle, DMA_IT_HT | DMA_IT_TC);
  }

  clockCommandInit();
}

void App_RtosInit(void)
{
  s_logMutex = osMutexNew(NULL);
}

/* ======================================================================== */
/*  SensorTask: trung bình 64 mẫu ADC, lọc EMA, lưu giá trị đỉnh               */
/* ======================================================================== */
static float s_vNow, s_vPeak;

static void Sensor_Get(float *vNow, float *vPeak)
{
  osMutexAcquire(sensorMutexHandle, osWaitForever);
  *vNow = s_vNow;
  *vPeak = s_vPeak;
  osMutexRelease(sensorMutexHandle);
}

static void Sensor_ResetPeak(void)
{
  osMutexAcquire(sensorMutexHandle, osWaitForever);
  s_vPeak = s_vNow;
  osMutexRelease(sensorMutexHandle);
}

void StartSensorTask(void *argument)
{
  (void)argument;
  float ema = -1.0f;
  for (;;) {
    uint32_t sum = 0;
    for (int i = 0; i < ADC_BUF_LEN; i++) sum += s_adcBuf[i];
    float v = MQ3_AdcToVout((uint16_t)(sum / ADC_BUF_LEN));
    ema = (ema < 0.0f) ? v : ema + 0.3f * (v - ema);

    osMutexAcquire(sensorMutexHandle, osWaitForever);
    s_vNow = ema;
    if (ema > s_vPeak) s_vPeak = ema;
    osMutexRelease(sensorMutexHandle);

    osDelay(SENSOR_PERIOD_MS);
  }
}

/* ======================================================================== */
/*  ButtonTask: B1 (PA0, nhấn = mức 1)                                        */
/* ======================================================================== */
static void postEvent(AppEventType t, const uint8_t *uid)
{
  AppEvent_t e;
  memset(&e, 0, sizeof e);
  e.type = t;
  if (uid) memcpy(e.uid, uid, 4);
  osMessageQueuePut(appEventQueueHandle, &e, 0, 0);
}

void StartButtonTask(void *argument)
{
  (void)argument;
  bool prev = false, longSent = false;
  uint32_t tDown = 0;
  for (;;) {
    bool pressed = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET);
    uint32_t t = nowMs();
    if (pressed && !prev) {                                   /* vừa nhấn xuống */
      tDown = t;
      longSent = false;
    }
    if (pressed && !longSent && t - tDown >= BTN_LONG_MS) {   /* giữ đủ 3 s: báo ngay */
      postEvent(EVT_BTN_LONG, NULL);
      longSent = true;
    }
    if (!pressed && prev && !longSent && t - tDown >= BTN_DEBOUNCE_MS) {
      postEvent(EVT_BTN_SHORT, NULL);                        /* nhả ra trước 3 s */
    }
    prev = pressed;
    osDelay(BUTTON_PERIOD_MS);
  }
}

/* ======================================================================== */
/*  RfidTask                                                                 */
/* ======================================================================== */
void StartRfidTask(void *argument)
{
  (void)argument;
  uint8_t uid[4], last[4] = {0};
  uint32_t tLast = 0;
  bool hasLast = false;
  for (;;) {
    if (RFID_ReadUid(uid) == RFID_OK) {
      uint32_t t = nowMs();
      if (!hasLast || memcmp(uid, last, 4) != 0 || t - tLast >= RFID_SAME_CARD_MS) {
        char s[12];
        Fmt_Uid(s, sizeof s, uid);
        App_Log("[RFID] UID=%s\r\n", s);   /* chép UID này vào data/users.txt */
        postEvent(EVT_CARD, uid);
      }
      memcpy(last, uid, 4);
      tLast = t;
      hasLast = true;
    }
    osDelay(RFID_PERIOD_MS);
  }
}

/* ======================================================================== */
/*  AppTask: máy trạng thái                                                   */
/* ======================================================================== */
static Fsm_t   s_fsm;
static UiMsg_t s_ui;   /* static: UiMsg_t khá lớn, không để trên stack */

static void updateLeds(uint32_t now)
{
  bool g = false, r = false, blink = ((now / 250u) & 1u) != 0u;
  if (s_fsm.state == ST_RESULT && s_fsm.hasResult) {
    uint8_t l = s_fsm.result.level;
    if (l == 0)      g = true;
    else if (l == 3) r = blink;
    else             r = true;
  } else if (s_fsm.popup[0]) {
    r = blink;
  } else if (s_fsm.state == ST_MEASURING) {
    g = blink;
  }
  HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, g ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_RED_PORT,   LED_RED_PIN,   r ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void logResult(const Record_t *r)
{
  char uid[12], t[24], v[12], mg[12], bl[12];
  Fmt_Uid(uid, sizeof uid, r->uid);
  DateTime_Format(t, sizeof t, &r->time);
  Fmt_Fixed(v, sizeof v, r->volt, 3);
  Fmt_Fixed(mg, sizeof mg, r->mgL, 3);
  Fmt_Fixed(bl, sizeof bl, r->mg100, 1);
  App_Log("[RESULT] %s UID=%s V=%s mgL=%s mg100ml=%s level=%u\r\n", t, uid, v, mg, bl, r->level);
}

void StartAppTask(void *argument)
{
  (void)argument;
  uint32_t lastUi = 0, lastLog = 0;
  History_Clear();
  Fsm_Init(&s_fsm, nowMs(), WARMUP_MS);

  for (;;) {
    AppEvent_t e;
    uint32_t act = ACT_NONE;
    osStatus_t st = osMessageQueueGet(appEventQueueHandle, &e, NULL, SENSOR_PERIOD_MS);
    uint32_t now = nowMs();
    float vNow, vPeak;
    Sensor_Get(&vNow, &vPeak);

    if (st == osOK) {
      act |= Fsm_OnEvent(&s_fsm, &e, now, vNow);
      App_Log("[APP] event=%d -> state=%s\r\n", (int)e.type, Fsm_StateName(s_fsm.state));
    }
    if (act & ACT_START_PEAK) {
      Sensor_ResetPeak();
      Sensor_Get(&vNow, &vPeak);
    }

    act |= Fsm_OnTick(&s_fsm, now, vNow, vPeak);

    if (act & ACT_RESULT) {
      App_GetClock(&s_fsm.result.time);
      History_Push(&s_fsm.result);
      logResult(&s_fsm.result);
    }

    updateLeds(now);

    if ((act & ACT_UI) || now - lastUi >= APP_UI_PERIOD_MS) {
      Fsm_BuildUi(&s_fsm, now, vNow, &s_ui);
      if (act & ACT_GOTO_HISTORY)   s_ui.type = UI_GOTO_HISTORY;
      else if (act & ACT_GOTO_MAIN) s_ui.type = UI_GOTO_MAIN;
      osMessageQueuePut(uiQueueHandle, &s_ui, 0, (s_ui.type == UI_UPDATE) ? 0 : 100);
      lastUi = now;
    }

    if (now - lastLog >= 1000u) {      /* 1 dòng/giây: dùng để vẽ đồ thị khi hiệu chuẩn */
      char v[12];
      Fmt_Fixed(v, sizeof v, vNow, 3);
      App_Log("[MQ3] t=%lu state=%s V=%s\r\n", (unsigned long)now,
              Fsm_StateName(s_fsm.state), v);
      lastLog = now;
    }
  }
}
