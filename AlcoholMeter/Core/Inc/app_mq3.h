/**
 * @file    app_mq3.h
 * @brief   Quy đổi tín hiệu MQ3: ADC -> điện áp -> Rs -> mg/L khí thở -> mg/100ml máu -> mức.
 *          Chỉ là phép tính (không truy cập phần cứng) nên kiểm thử được trên PC.
 */
#ifndef APP_MQ3_H
#define APP_MQ3_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Giá trị ADC 12 bit -> điện áp chân AO của MQ3 (V), đã bù mạch chia áp. */
float MQ3_AdcToVout(uint16_t adc);

/**
 * @brief  Điện trở cảm biến Rs (kOhm) từ điện áp AO.
 *         Rs = RL * (Vcc - Vout) / Vout
 */
float MQ3_Rs(float vout);

/** @brief R0 (kOhm) tính từ điện áp đo trong không khí sạch: R0 = Rs_sạch / 60. */
float MQ3_R0FromCleanAir(float voutClean);

/** @brief Nồng độ cồn khí thở (mg/L) = A * (Rs/R0)^B, chặn trên ở MGL_SENSOR_MAX. */
float MQ3_MgL(float rs, float r0);

/** @brief Quy đổi sang máu: mg/100ml = BREATH_TO_BLOOD × mg/L. */
float MQ3_Mg100ml(float mgL);

/** @brief Phân mức theo quy định VN: 0 = không phát hiện, 1, 2, 3. */
uint8_t MQ3_Level(float mgL);

/** @brief Chuỗi mô tả mức (UTF-8), ví dụ "MỨC 1 (≤ 0,25 mg/L)". */
const char *MQ3_LevelText(uint8_t level);

/** @brief Ngưỡng thấp (V) để cho phép đo lượt tiếp theo, tính từ điện áp nền. */
float MQ3_LowThreshold(float voutClean);

/** @brief Phần trăm cho thanh hiển thị: 0% tại nền, 100% tại Vcc. */
uint8_t MQ3_BarPercent(float vout, float voutClean);

#ifdef __cplusplus
}
#endif
#endif /* APP_MQ3_H */
