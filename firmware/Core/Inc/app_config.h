/**
 * @file    app_config.h
 * @brief   Tham số cấu hình của máy thổi nồng độ cồn.
 *          Các giá trị đánh dấu "TODO đo" phải đo/hiệu chuẩn lại trên linh kiện thật.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------- MQ3 / ADC ---------------- */
#define ADC_VREF                3.0f     /* VDDA của kit STM32F429I-DISC1 là 3 V          */
#define ADC_MAX_COUNT           4095.0f  /* ADC 12 bit                                    */
#define MQ3_DIVIDER_GAIN        2.0f     /* Chia áp 10k/10k: V_AO = V_PC3 * 2             */
#define MQ3_VCC                 5.0f     /* Điện áp cấp cho MQ3 (V)                       */
#define MQ3_RL_KOHM             1.0f     /* TODO đo: điện trở tải RL trên module (kOhm)   */
#define MQ3_CLEAN_AIR_RATIO     60.0f    /* Rs/R0 trong không khí sạch (datasheet MQ-3)   */
#define MQ3_CURVE_A             0.4f     /* TODO fit: mg/L = A * (Rs/R0)^B                 */
#define MQ3_CURVE_B             (-1.5f)  /* TODO fit                                      */
#define MQ3_LOW_THRESHOLD_GAIN  1.10f    /* Ngưỡng thấp = V_sạch * 1.10                   */
#define MQ3_LOW_THRESHOLD_MIN_V 0.20f    /* Ngưỡng thấp tối thiểu (V) phòng V_sạch quá nhỏ */

/* ---------------- Quy đổi & phân mức ---------------- */
#define BREATH_TO_BLOOD         200.0f   /* Theo quy định VN: 0,25 mg/L khí thở = 50 mg/100ml máu */
#define MGL_SENSOR_MAX          10.0f    /* Dải đo của MQ-3 (datasheet): tối đa 10 mg/L   */
#define MGL_DETECT_MIN          0.05f    /* Dưới mức này coi là "không phát hiện" (nhiễu) */
#define MGL_LEVEL1_MAX          0.25f    /* Mức 1: (0 ; 0.25] mg/L                         */
#define MGL_LEVEL2_MAX          0.40f    /* Mức 2: (0.25 ; 0.40] mg/L; > 0.40 là mức 3     */

/* ---------------- Thời gian (ms) ---------------- */
#define WARMUP_MS               60000u   /* Thời gian làm nóng cảm biến sau khi bật nguồn */
#define MEASURE_MS              10000u   /* Thời gian thổi                                */
#define RESULT_HOLD_MS          10000u   /* Giữ màn kết quả rồi quay về chờ quẹt thẻ      */
#define POPUP_MS                2500u    /* Thời gian hiện popup cảnh báo                 */
#define BTN_LONG_MS             3000u    /* Giữ B1 bao lâu thì tính là nhấn giữ           */
#define BTN_DEBOUNCE_MS         30u      /* Nhấn ngắn hơn mức này coi là dội phím         */
#define RFID_SAME_CARD_MS       2000u    /* Bỏ qua cùng 1 thẻ quẹt lặp lại trong khoảng này */

/* ---------------- Chu kỳ task (ms) ---------------- */
#define SENSOR_PERIOD_MS        50u
#define BUTTON_PERIOD_MS        10u
#define RFID_PERIOD_MS          200u
#define APP_UI_PERIOD_MS        200u     /* Gửi cập nhật realtime lên giao diện           */

/* ---------------- RTC ---------------- */
/* Bỏ comment dòng dưới, build + nạp MỘT lần để đặt giờ DS1307 theo giờ biên dịch,
 * sau đó comment lại và nạp lần nữa (nếu không, mỗi lần reset sẽ đặt lại giờ cũ). */
/* #define APP_RTC_SET_FROM_BUILD_TIME */

#endif /* APP_CONFIG_H */
