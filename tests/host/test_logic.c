/**
 * Kiểm thử logic trên PC (không cần kit): quy đổi MQ3, định dạng, ngày giờ,
 * lịch sử, tra cứu thẻ, máy trạng thái.
 * Chạy: bash tests/host/run.sh
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "app_datetime.h"
#include "app_fmt.h"
#include "app_fsm.h"
#include "app_history.h"
#include "app_mq3.h"
#include "app_users_db.h"

static int g_fail, g_pass;
#define CHECK(cond) do { if (cond) g_pass++; else { g_fail++; \
  printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define NEAR(a, b, eps) (fabsf((float)(a) - (float)(b)) <= (eps))

static void test_fmt(void)
{
  char b[32];
  Fmt_Fixed(b, sizeof b, 1.234f, 2);   CHECK(strcmp(b, "1.23") == 0);
  Fmt_Fixed(b, sizeof b, 0.0456f, 3);  CHECK(strcmp(b, "0.046") == 0);
  Fmt_Fixed(b, sizeof b, -2.5f, 1);    CHECK(strcmp(b, "-2.5") == 0);
  Fmt_Fixed(b, sizeof b, 9.999f, 2);   CHECK(strcmp(b, "10.00") == 0);
  Fmt_Fixed(b, sizeof b, 3.7f, 0);     CHECK(strcmp(b, "4") == 0);

  const uint8_t uid[4] = {0xA3, 0xF2, 0x1C, 0x09};
  Fmt_Uid(b, sizeof b, uid);           CHECK(strcmp(b, "A3F21C09") == 0);

  /* "Đỗ" = Đ(2 byte) ỗ(3 byte); cắt ở 4 byte không được làm vỡ "ỗ" */
  Fmt_Utf8Copy(b, 5, "Đỗ Văn Tài");    CHECK(strcmp(b, "Đ") == 0);
  Fmt_Utf8Copy(b, 6, "Đỗ Văn Tài");    CHECK(strcmp(b, "Đỗ") == 0);
  Fmt_Utf8Copy(b, sizeof b, "abc");    CHECK(strcmp(b, "abc") == 0);
}

static void test_mq3(void)
{
  CHECK(NEAR(MQ3_AdcToVout(0), 0.0f, 1e-6f));
  CHECK(NEAR(MQ3_AdcToVout(4095), 3.0f * 2.0f, 1e-4f));

  /* Không khí sạch: Rs/R0 = 60 -> gần 0 mg/L, mức vẫn là "không phát hiện" */
  float vClean = 0.4f;
  float r0 = MQ3_R0FromCleanAir(vClean);
  CHECK(NEAR(MQ3_Rs(vClean) / r0, 60.0f, 1e-3f));
  CHECK(MQ3_MgL(MQ3_Rs(vClean), r0) < MGL_DETECT_MIN);
  CHECK(MQ3_Level(MQ3_MgL(MQ3_Rs(vClean), r0)) == 0);

  /* Rs/R0 = 1 -> đúng A = 0.4 mg/L */
  CHECK(NEAR(MQ3_MgL(r0, r0), MQ3_CURVE_A, 1e-4f));

  /* Điện áp càng cao -> nồng độ càng cao (đơn điệu) */
  float prev = -1.0f;
  for (float v = 0.5f; v < 4.9f; v += 0.25f) {
    float m = MQ3_MgL(MQ3_Rs(v), r0);
    CHECK(m >= prev);
    prev = m;
  }
  CHECK(MQ3_Rs(0.0f) > 0.0f);          /* không chia cho 0 */
  CHECK(MQ3_Rs(6.0f) > 0.0f);

  CHECK(NEAR(MQ3_Mg100ml(0.25f), 50.0f, 1e-3f));   /* khớp bảng mức quy định VN */
  CHECK(NEAR(MQ3_Mg100ml(0.40f), 80.0f, 1e-3f));
  CHECK(NEAR(MQ3_MgL(MQ3_Rs(6.0f), r0), MGL_SENSOR_MAX, 1e-6f));   /* AO bão hòa */
  CHECK(MQ3_Level(0.0f) == 0);
  CHECK(MQ3_Level(0.10f) == 1);
  CHECK(MQ3_Level(0.25f) == 1);
  CHECK(MQ3_Level(0.30f) == 2);
  CHECK(MQ3_Level(0.40f) == 2);
  CHECK(MQ3_Level(0.41f) == 3);

  CHECK(NEAR(MQ3_LowThreshold(1.0f), 1.1f, 1e-5f));
  CHECK(NEAR(MQ3_LowThreshold(0.05f), MQ3_LOW_THRESHOLD_MIN_V, 1e-6f));
  CHECK(MQ3_BarPercent(0.4f, 0.4f) == 0);
  CHECK(MQ3_BarPercent(5.0f, 0.4f) == 100);
  CHECK(MQ3_BarPercent(0.1f, 0.4f) == 0);
}

static void test_datetime(void)
{
  CHECK(Bcd2Bin(0x59) == 59);
  CHECK(Bin2Bcd(47) == 0x47);
  for (int i = 0; i < 100; i++) CHECK(Bcd2Bin(Bin2Bcd((uint8_t)i)) == i);

  DateTime_t t;
  DateTime_FromBuild("Dec 28 2026", "08:30:05", &t);
  CHECK(t.year == 2026 && t.month == 12 && t.day == 28);
  CHECK(t.hour == 8 && t.min == 30 && t.sec == 5);
  CHECK(t.dow == 2);                       /* 28/12/2026 là Thứ hai -> 2 */
  DateTime_FromBuild("Jan  5 2027", "23:59:59", &t);
  CHECK(t.day == 5 && t.month == 1 && t.year == 2027);

  char b[32];
  DateTime_FromBuild("Dec 28 2026", "08:30:05", &t);
  DateTime_Format(b, sizeof b, &t);        CHECK(strcmp(b, "08:30:05 28/12/2026") == 0);
  DateTime_FormatShort(b, sizeof b, &t);   CHECK(strcmp(b, "08:30 28/12") == 0);
}

static void test_clock_command(void)
{
  DateTime_t t;
  CHECK(DateTime_ParseCommand("T=2026-12-28 08:30:05", &t) == 0);
  CHECK(t.year == 2026 && t.month == 12 && t.day == 28 && t.dow == 2);
  CHECK(t.hour == 8 && t.min == 30 && t.sec == 5);
  CHECK(DateTime_ParseCommand("T=2028-02-29 23:59:59", &t) == 0);
  static const char *bad[] = {"", "T=", "T=2026-12-28 08:30", "T=2026-12-28 08:30:055", "X=2026-12-28 08:30:05",
    "T=2026-02-29 08:30:05", "T=2026-13-01 08:30:05", "T=2026-00-01 08:30:05", "T=2026-12-32 08:30:05",
    "T=2026-12-28 24:00:00", "T=2026-12-28 08:60:00", "T=1999-12-28 08:30:05", "T=2026-1a-28 08:30:05"};
  for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
    t.year = 1234;
    CHECK(DateTime_ParseCommand(bad[i], &t) == -1 && t.year == 1234);
  }
}

static void test_history(void)
{
  History_Clear();
  CHECK(History_Count() == 0);
  CHECK(History_Get(0) == NULL);
  Record_t r;
  for (int i = 1; i <= 5; i++) {
    memset(&r, 0, sizeof r);
    r.mgL = (float)i;
    History_Push(&r);
  }
  CHECK(History_Count() == 3);
  CHECK(History_Get(0)->mgL == 5.0f);      /* mới nhất trước */
  CHECK(History_Get(1)->mgL == 4.0f);
  CHECK(History_Get(2)->mgL == 3.0f);
  CHECK(History_Get(3) == NULL);

  char line[UI_HIST_LEN];
  memset(&r, 0, sizeof r);
  strcpy(r.name, "Trần Hoài Nam");
  DateTime_FromBuild("Dec 28 2026", "08:30:05", &r.time);
  r.mgL = 0.123f; r.level = 1;
  History_FormatLine(line, sizeof line, &r);
  CHECK(strcmp(line, "08:30 28/12  Trần Hoài Nam  0.123 mg/L  M1") == 0);
}

static void test_users(void)
{
  CHECK(g_userCount >= 1);
  const uint8_t known[4] = {0xA3, 0xCA, 0xEE, 0x0D};   /* móc khoá trong data/users.txt */
  const uint8_t unknown[4] = {0xDE, 0xAD, 0xBE, 0xEF};
  CHECK(Users_Lookup(known) != NULL && strcmp(Users_Lookup(known), "Trần Hoài Nam") == 0);
  CHECK(Users_Lookup(unknown) == NULL);
}

static AppEvent_t ev(AppEventType t, uint8_t last)
{
  AppEvent_t e;
  memset(&e, 0, sizeof e);
  e.type = t;
  e.uid[3] = last;
  return e;
}

static void test_fsm(void)
{
  Fsm_t f;
  UiMsg_t ui;
  uint32_t t = 1000, a;
  const float vClean = 0.40f;
  AppEvent_t e;

  History_Clear();
  Fsm_Init(&f, t, WARMUP_MS);
  CHECK(f.state == ST_WARMUP);

  /* B1 khi đang làm nóng -> cảnh báo, không đo */
  e = ev(EVT_BTN_SHORT, 0);
  a = Fsm_OnEvent(&f, &e, t, vClean);
  CHECK(a == ACT_UI && f.popup[0] && f.state == ST_WARMUP);
  Fsm_BuildUi(&f, t, vClean, &ui);
  CHECK(strstr(ui.status, "làm nóng") != NULL);

  /* Popup tự tắt sau POPUP_MS */
  a = Fsm_OnTick(&f, t + POPUP_MS, vClean, vClean);
  CHECK((a & ACT_UI) && f.popup[0] == '\0');

  /* Hết làm nóng -> IDLE, hiệu chuẩn R0 và ngưỡng thấp */
  t += WARMUP_MS;
  a = Fsm_OnTick(&f, t, vClean, vClean);
  CHECK(f.state == ST_IDLE && (a & ACT_UI));
  CHECK(NEAR(f.vClean, vClean, 1e-6f) && f.r0 > 0.0f);
  CHECK(NEAR(f.vLow, MQ3_LowThreshold(vClean), 1e-6f));

  /* B1 khi chưa quẹt thẻ -> cảnh báo */
  e = ev(EVT_BTN_SHORT, 0);
  Fsm_OnEvent(&f, &e, t, vClean);
  CHECK(f.state == ST_IDLE && strstr(f.popup, "Chưa quẹt thẻ") != NULL);

  /* Quẹt thẻ đã đăng ký -> CARD_OK, có tên */
  e = ev(EVT_CARD, 0x0D);
  e.uid[0] = 0xA3; e.uid[1] = 0xCA; e.uid[2] = 0xEE;
  a = Fsm_OnEvent(&f, &e, t, vClean);
  CHECK(f.state == ST_CARD_OK && f.hasUser && strcmp(f.name, "Trần Hoài Nam") == 0);
  CHECK(f.popup[0] == '\0');
  Fsm_BuildUi(&f, t, vClean, &ui);
  CHECK(strcmp(ui.uid, "A3CAEE0D") == 0 && strcmp(ui.name, "Trần Hoài Nam") == 0);

  /* B1 khi cảm biến chưa về ngưỡng -> cảnh báo, không đo */
  e = ev(EVT_BTN_SHORT, 0);
  a = Fsm_OnEvent(&f, &e, t, f.vLow + 0.5f);
  CHECK(f.state == ST_CARD_OK && strstr(f.popup, "ngưỡng") != NULL && !(a & ACT_START_PEAK));

  /* B1 khi dưới ngưỡng -> bắt đầu đo */
  a = Fsm_OnEvent(&f, &e, t, vClean);
  CHECK(f.state == ST_MEASURING && (a & ACT_START_PEAK));

  /* Đang đo: giữ B1 và quẹt thẻ khác đều bị bỏ qua */
  e = ev(EVT_BTN_LONG, 0);
  CHECK(Fsm_OnEvent(&f, &e, t + 100, vClean) == ACT_NONE && !f.viewHistory);
  e = ev(EVT_CARD, 0x02);
  CHECK(Fsm_OnEvent(&f, &e, t + 100, vClean) == ACT_NONE && f.uid[3] == 0x0D);

  /* Chưa hết 10 s thì vẫn đang đo */
  a = Fsm_OnTick(&f, t + MEASURE_MS - 1, 2.0f, 3.5f);
  CHECK(f.state == ST_MEASURING && !(a & ACT_RESULT));

  /* Hết 10 s -> RESULT, tính từ điện áp đỉnh */
  t += MEASURE_MS;
  a = Fsm_OnTick(&f, t, 2.0f, 3.5f);
  CHECK(f.state == ST_RESULT && (a & ACT_RESULT) && f.hasResult);
  CHECK(NEAR(f.result.volt, 3.5f, 1e-6f) && f.result.mgL > 0.0f);
  CHECK(f.result.level == MQ3_Level(f.result.mgL));
  CHECK(strcmp(f.result.name, "Trần Hoài Nam") == 0);
  Fsm_BuildUi(&f, t, 2.0f, &ui);
  CHECK(ui.level == f.result.level && NEAR(ui.mgL, f.result.mgL, 1e-6f));
  CHECK(strstr(ui.status, "Kết quả đo") != NULL);          /* chưa có giờ RTC */
  CHECK(ui.barPercent == MQ3_BarPercent(3.5f, f.vClean));  /* thanh đứng theo kết quả */
  DateTime_FromBuild("Dec 28 2026", "08:30:05", &f.result.time);
  Fsm_BuildUi(&f, t, 0.1f, &ui);
  CHECK(strstr(ui.status, "Đo lúc 08:30:05 28/12/2026") != NULL);
  CHECK(ui.barPercent == MQ3_BarPercent(3.5f, f.vClean));
  History_Push(&f.result);

  /* Giữ B1 -> sang lịch sử; nhấn ngắn ở màn lịch sử bị bỏ qua; giữ B1 -> về */
  e = ev(EVT_BTN_LONG, 0);
  a = Fsm_OnEvent(&f, &e, t, 2.0f);
  CHECK(f.viewHistory && (a & ACT_GOTO_HISTORY));
  Fsm_BuildUi(&f, t, 2.0f, &ui);
  CHECK(strstr(ui.hist[0], "Trần Hoài Nam") != NULL && strstr(ui.hist[1], "trống") != NULL);
  e = ev(EVT_BTN_SHORT, 0);
  CHECK(Fsm_OnEvent(&f, &e, t, vClean) == ACT_NONE);
  e = ev(EVT_BTN_LONG, 0);
  a = Fsm_OnEvent(&f, &e, t, 2.0f);
  CHECK(!f.viewHistory && (a & ACT_GOTO_MAIN));

  /* Ở RESULT, cảm biến còn cao -> chưa cho đo lại */
  e = ev(EVT_BTN_SHORT, 0);
  Fsm_OnEvent(&f, &e, t + 10, 2.0f);
  CHECK(f.state == ST_RESULT && strstr(f.popup, "ngưỡng") != NULL);

  /* Hết thời gian giữ kết quả -> IDLE, xóa người dùng */
  a = Fsm_OnTick(&f, t + RESULT_HOLD_MS, vClean, vClean);
  CHECK(f.state == ST_IDLE && !f.hasUser);

  /* Thẻ lạ -> vẫn cho đo, tên "Không rõ" */
  e = ev(EVT_CARD, 0x77);
  Fsm_OnEvent(&f, &e, t + RESULT_HOLD_MS, vClean);
  CHECK(f.state == ST_CARD_OK && strstr(f.name, "Không rõ") != NULL);

  /* Quẹt thẻ trong lúc làm nóng: giữ người dùng, hết làm nóng vào thẳng CARD_OK */
  Fsm_Init(&f, 0, 1000);
  e = ev(EVT_CARD, 0x02);
  Fsm_OnEvent(&f, &e, 10, vClean);
  CHECK(f.state == ST_WARMUP && f.hasUser);
  Fsm_OnTick(&f, 1000, vClean, vClean);
  CHECK(f.state == ST_CARD_OK && strcmp(f.name, "Vũ Tuấn Minh") == 0);

  /* Bộ đếm ms tràn số (uint32) không làm hỏng việc tính hết giờ */
  Fsm_Init(&f, 0xFFFFFF00u, 1000);
  Fsm_OnTick(&f, 0xFFFFFF00u + 999u, vClean, vClean);
  CHECK(f.state == ST_WARMUP);
  Fsm_OnTick(&f, 0xFFFFFF00u + 1000u, vClean, vClean);   /* tràn qua 0 */
  CHECK(f.state == ST_IDLE);
}

int main(void)
{
  test_fmt();
  test_mq3();
  test_datetime();
  test_clock_command();
  test_history();
  test_users();
  test_fsm();
  printf("\n%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
