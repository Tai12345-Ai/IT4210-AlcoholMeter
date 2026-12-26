/**
 * @file    app_fsm.c
 * @brief   Máy trạng thái đo nồng độ cồn (xem app_fsm.h).
 */
#include "app_fsm.h"
#include "app_config.h"
#include "app_datetime.h"
#include "app_fmt.h"
#include "app_history.h"
#include "app_mq3.h"
#include "app_users_db.h"
#include <stdio.h>
#include <string.h>

static void enter(Fsm_t *f, FsmState s, uint32_t now)
{
  f->state = s;
  f->tState = now;
}

static void showPopup(Fsm_t *f, uint32_t now, const char *msg)
{
  Fmt_Utf8Copy(f->popup, sizeof f->popup, msg);
  f->tPopup = now;
}

static uint32_t secondsLeft(uint32_t now, uint32_t t0, uint32_t total)
{
  uint32_t el = now - t0;
  return (el >= total) ? 0u : (total - el + 999u) / 1000u;
}

void Fsm_Init(Fsm_t *f, uint32_t now, uint32_t warmupMs)
{
  memset(f, 0, sizeof(*f));
  f->warmupMs = warmupMs;
  enter(f, ST_WARMUP, now);
}

uint32_t Fsm_OnEvent(Fsm_t *f, const AppEvent_t *e, uint32_t now, float vNow)
{
  switch (e->type) {

  case EVT_BTN_LONG:
    if (f->state == ST_MEASURING) return ACT_NONE;      /* không cho đổi màn khi đang đo */
    f->viewHistory = !f->viewHistory;
    return ACT_UI | (f->viewHistory ? ACT_GOTO_HISTORY : ACT_GOTO_MAIN);

  case EVT_BTN_SHORT:
    if (f->viewHistory) return ACT_NONE;                 /* màn lịch sử: bỏ qua nhấn ngắn */
    switch (f->state) {
    case ST_WARMUP:
      showPopup(f, now, "Cảm biến đang làm nóng, vui lòng chờ…");
      return ACT_UI;
    case ST_IDLE:
      showPopup(f, now, "Chưa quẹt thẻ! Vui lòng quẹt thẻ trước khi đo.");
      return ACT_UI;
    case ST_MEASURING:
      return ACT_NONE;
    case ST_CARD_OK:
    case ST_RESULT:
      if (!f->hasUser) {
        showPopup(f, now, "Chưa quẹt thẻ! Vui lòng quẹt thẻ trước khi đo.");
        return ACT_UI;
      }
      if (vNow >= f->vLow) {
        char v1[12], v2[12], msg[112];
        Fmt_Fixed(v1, sizeof v1, vNow, 2);
        Fmt_Fixed(v2, sizeof v2, f->vLow, 2);
        snprintf(msg, sizeof msg, "Cảm biến chưa về ngưỡng (%s V ≥ %s V). Vui lòng chờ…", v1, v2);
        showPopup(f, now, msg);
        return ACT_UI;
      }
      f->popup[0] = '\0';
      enter(f, ST_MEASURING, now);
      return ACT_UI | ACT_START_PEAK;
    }
    return ACT_NONE;

  case EVT_CARD: {
    if (f->state == ST_MEASURING) return ACT_NONE;        /* đang đo: không đổi người */
    memcpy(f->uid, e->uid, 4);
    f->hasUser = true;
    const char *n = Users_Lookup(e->uid);
    Fmt_Utf8Copy(f->name, sizeof f->name, n ? n : "Không rõ (chưa đăng ký)");
    f->popup[0] = '\0';
    if (f->state != ST_WARMUP) enter(f, ST_CARD_OK, now);
    return ACT_UI;
  }
  }
  return ACT_NONE;
}

uint32_t Fsm_OnTick(Fsm_t *f, uint32_t now, float vNow, float vPeak)
{
  uint32_t act = ACT_NONE;

  if (f->popup[0] && now - f->tPopup >= POPUP_MS) {
    f->popup[0] = '\0';
    act |= ACT_UI;
  }

  switch (f->state) {
  case ST_WARMUP:
    if (now - f->tState >= f->warmupMs) {
      /* Hiệu chuẩn R0 và ngưỡng thấp theo không khí lúc khởi động */
      f->vClean = vNow;
      f->r0     = MQ3_R0FromCleanAir(vNow);
      f->vLow   = MQ3_LowThreshold(vNow);
      enter(f, f->hasUser ? ST_CARD_OK : ST_IDLE, now);
      act |= ACT_UI;
    }
    break;

  case ST_MEASURING:
    if (now - f->tState >= MEASURE_MS) {
      Record_t *r = &f->result;
      memset(r, 0, sizeof(*r));
      memcpy(r->uid, f->uid, 4);
      Fmt_Utf8Copy(r->name, sizeof r->name, f->name);
      r->volt  = vPeak;
      r->mgL   = MQ3_MgL(MQ3_Rs(vPeak), f->r0);
      r->mg100 = MQ3_Mg100ml(r->mgL);
      r->level = MQ3_Level(r->mgL);
      f->hasResult = true;
      enter(f, ST_RESULT, now);
      act |= ACT_UI | ACT_RESULT;
    }
    break;

  case ST_RESULT:
    if (now - f->tState >= RESULT_HOLD_MS) {
      f->hasUser = false;
      f->hasResult = false;
      enter(f, ST_IDLE, now);
      act |= ACT_UI;
    }
    break;

  default:
    break;
  }
  return act;
}

void Fsm_BuildUi(const Fsm_t *f, uint32_t now, float vNow, UiMsg_t *out)
{
  memset(out, 0, sizeof(*out));
  out->type  = UI_UPDATE;
  out->level = UI_LEVEL_NONE;

  switch (f->state) {
  case ST_WARMUP:
    snprintf(out->status, sizeof out->status, "Đang làm nóng cảm biến… còn %lu s",
             (unsigned long)secondsLeft(now, f->tState, f->warmupMs));
    break;
  case ST_IDLE:
    snprintf(out->status, sizeof out->status, "Vui lòng quẹt thẻ nhân viên");
    break;
  case ST_CARD_OK:
    snprintf(out->status, sizeof out->status, "Bấm B1 để bắt đầu đo");
    break;
  case ST_MEASURING:
    snprintf(out->status, sizeof out->status, "Hãy thổi đều vào cảm biến… %lu s",
             (unsigned long)secondsLeft(now, f->tState, MEASURE_MS));
    break;
  case ST_RESULT:
    if (f->result.time.day != 0) {                     /* đề bài: hiện thời điểm đo */
      char t[24];
      DateTime_Format(t, sizeof t, &f->result.time);
      snprintf(out->status, sizeof out->status, "Đo lúc %s\nBấm B1 để đo lại", t);
    } else {                                           /* chưa đọc được DS1307 */
      snprintf(out->status, sizeof out->status, "Kết quả đo. Bấm B1 để đo lại");
    }
    break;
  }
  Fmt_Utf8Copy(out->popup, sizeof out->popup, f->popup);

  if (f->hasUser) {
    Fmt_Uid(out->uid, sizeof out->uid, f->uid);
    Fmt_Utf8Copy(out->name, sizeof out->name, f->name);
  } else {
    snprintf(out->uid, sizeof out->uid, "--------");
    snprintf(out->name, sizeof out->name, "--");
  }

  if (f->state == ST_RESULT && f->hasResult) {
    out->volt  = f->result.volt;
    out->mgL   = f->result.mgL;
    out->mg100 = f->result.mg100;
    out->level = f->result.level;
    Fmt_Utf8Copy(out->levelText, sizeof out->levelText, MQ3_LevelText(f->result.level));
  } else {
    out->volt = vNow;
    if (f->state != ST_WARMUP) {
      out->mgL   = MQ3_MgL(MQ3_Rs(vNow), f->r0);   /* ước lượng thời gian thực */
      out->mg100 = MQ3_Mg100ml(out->mgL);
    }
    snprintf(out->levelText, sizeof out->levelText, "--");
  }
  out->barPercent = (f->state == ST_WARMUP) ? 0 : MQ3_BarPercent(out->volt, f->vClean); /* RESULT: đứng theo kết quả */

  for (int i = 0; i < UI_HIST_LINES; i++) {
    const Record_t *r = History_Get(i);
    if (r) History_FormatLine(out->hist[i], UI_HIST_LEN, r);
    else   snprintf(out->hist[i], UI_HIST_LEN, "%d. (trống)", i + 1);
  }
}

const char *Fsm_StateName(FsmState s)
{
  static const char *names[] = {"WARMUP", "IDLE", "CARD_OK", "MEASURING", "RESULT"};
  return (s <= ST_RESULT) ? names[s] : "?";
}
