#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>

#include <cstdio>
#include <cstring>

#ifndef SIMULATOR
extern "C" {
#include "cmsis_os.h"
#include "app_datetime.h"
#include "app_ds1307.h"
#include "app_tasks.h"
extern osMessageQueueId_t uiQueueHandle;   // do CubeMX sinh trong main.c
}
#endif

Model::Model() : modelListener(0), tickCnt(0)
{
    std::memset(&last, 0, sizeof(last));
    last.type = UI_UPDATE;
    last.level = UI_LEVEL_NONE;
    std::snprintf(last.status, sizeof(last.status), "Đang khởi động…");
    std::snprintf(clock, sizeof(clock), "--:--:--");
#ifdef SIMULATOR
    demoStep = 0;
    makeDemo();
#endif
}

#ifndef SIMULATOR

void Model::tick()
{
    // 1) Nhận bản tin từ AppTask (không chờ: timeout 0 để không làm giật giao diện)
    static UiMsg_t m;   // static: UiMsg_t khá lớn
    while (osMessageQueueGet(uiQueueHandle, &m, NULL, 0) == osOK)
    {
        UiMsgType type = m.type;
        last = m;
        last.type = UI_UPDATE;          // màn hình mới mở chỉ cần hiển thị, không chuyển màn tiếp
        if (modelListener)
        {
            modelListener->onUiMsg(m);
        }
        if (type != UI_UPDATE)
        {
            break;                      // đang chuyển màn: để khung hình sau xử lý tiếp
        }
    }

    // PC gửi giờ qua USB (tools/set_time.ps1): ghi vào DS1307 rồi đọc lại hiển thị ngay
    DateTime_t cmd;
    if (App_TakeClockCommand(&cmd))
    {
        bool ok = (DS1307_SetTime(&cmd) == 0);
        App_Log(ok ? "[RTC] Da dat gio tu PC\r\n" : "[RTC] Loi ghi DS1307\r\n");
        tickCnt = 60;
    }

    // 2) Đọc giờ DS1307 mỗi ~1 s (60 tick). I2C3 dùng chung với cảm ứng, cùng task này.
    if (++tickCnt >= 60)
    {
        tickCnt = 0;
        DateTime_t t;
        if (DS1307_GetTime(&t) == 0)
        {
            DateTime_Format(clock, sizeof(clock), &t);
            App_SetClock(&t);
        }
        else
        {
            std::snprintf(clock, sizeof(clock), "--:--:-- RTC lỗi");
        }
        if (modelListener)
        {
            modelListener->onClock(clock);
        }
    }
}

#else  // SIMULATOR: dữ liệu giả để xem bố cục giao diện trên PC (Run Simulator, F5)

void Model::makeDemo()
{
    std::memset(&last, 0, sizeof(last));
    last.type = UI_UPDATE;
    std::snprintf(last.hist[0], UI_HIST_LEN, "08:30 28/12  Trần Hoài Nam  0.000 mg/L  M0");
    std::snprintf(last.hist[1], UI_HIST_LEN, "08:25 28/12  Đỗ Văn Tài  0.312 mg/L  M2");
    std::snprintf(last.hist[2], UI_HIST_LEN, "3. (trống)");

    switch (demoStep % 4)
    {
    case 0:
        std::snprintf(last.status, sizeof(last.status), "Vui lòng quẹt thẻ nhân viên");
        std::snprintf(last.uid, sizeof(last.uid), "--------");
        std::snprintf(last.name, sizeof(last.name), "--");
        std::snprintf(last.levelText, sizeof(last.levelText), "--");
        last.volt = 0.41f;
        last.level = UI_LEVEL_NONE;
        last.barPercent = 2;
        break;
    case 1:
        std::snprintf(last.status, sizeof(last.status), "Bấm B1 để bắt đầu đo");
        std::snprintf(last.uid, sizeof(last.uid), "A3F21C09");
        std::snprintf(last.name, sizeof(last.name), "Ngô Vũ Minh");
        std::snprintf(last.levelText, sizeof(last.levelText), "--");
        last.volt = 0.43f;
        last.level = UI_LEVEL_NONE;
        last.barPercent = 3;
        break;
    case 2:
        std::snprintf(last.status, sizeof(last.status), "Kết quả đo. Bấm B1 để đo lại");
        std::snprintf(last.uid, sizeof(last.uid), "A3F21C09");
        std::snprintf(last.name, sizeof(last.name), "Ngô Vũ Minh");
        std::snprintf(last.levelText, sizeof(last.levelText), "MỨC 2 (0,25–0,4 mg/L)");
        last.volt = 3.12f;
        last.mgL = 0.312f;
        last.mg100 = 62.4f;
        last.level = 2;
        last.barPercent = 59;
        break;
    default:
        std::snprintf(last.status, sizeof(last.status), "Bấm B1 để bắt đầu đo");
        std::snprintf(last.uid, sizeof(last.uid), "A3F21C09");
        std::snprintf(last.name, sizeof(last.name), "Ngô Vũ Minh");
        std::snprintf(last.levelText, sizeof(last.levelText), "--");
        std::snprintf(last.popup, sizeof(last.popup),
                      "Cảm biến chưa về ngưỡng (1.20 V ≥ 0.45 V). Vui lòng chờ…");
        last.volt = 1.20f;
        last.level = UI_LEVEL_NONE;
        last.barPercent = 17;
        break;
    }
}

void Model::tick()
{
    ++tickCnt;
    if (tickCnt % 60 == 0)
    {
        std::snprintf(clock, sizeof(clock), "08:30:%02d 28/12/2026", (tickCnt / 60) % 60);
        if (modelListener)
        {
            modelListener->onClock(clock);
        }
    }
    if (tickCnt % 180 == 0)              // ~3 s đổi một kịch bản
    {
        demoStep++;
        makeDemo();
        if (modelListener)
        {
            modelListener->onUiMsg(last);
        }
    }
}

#endif
