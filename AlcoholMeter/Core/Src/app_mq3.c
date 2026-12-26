/**
 * @file    app_mq3.c
 * @brief   Quy đổi tín hiệu MQ3 (xem app_mq3.h). Tham số nằm trong app_config.h.
 */
#include "app_mq3.h"
#include "app_config.h"
#include <math.h>

#define MQ3_VOUT_MIN 0.01f   /* Tránh chia cho 0 */

float MQ3_AdcToVout(uint16_t adc)
{
  return ((float)adc / ADC_MAX_COUNT) * ADC_VREF * MQ3_DIVIDER_GAIN;
}

float MQ3_Rs(float vout)
{
  if (vout < MQ3_VOUT_MIN) vout = MQ3_VOUT_MIN;
  if (vout > MQ3_VCC - MQ3_VOUT_MIN) vout = MQ3_VCC - MQ3_VOUT_MIN;
  return MQ3_RL_KOHM * (MQ3_VCC - vout) / vout;
}

float MQ3_R0FromCleanAir(float voutClean)
{
  return MQ3_Rs(voutClean) / MQ3_CLEAN_AIR_RATIO;
}

float MQ3_MgL(float rs, float r0)
{
  if (r0 <= 0.0f || rs <= 0.0f) return 0.0f;
  float mgL = MQ3_CURVE_A * powf(rs / r0, MQ3_CURVE_B);
  /* Giữ cả giá trị rất nhỏ để số nhích khi thổi (mức vẫn do MGL_DETECT_MIN quyết định);
   * chặn trên theo dải đo cảm biến để không hiện hàng trăm mg/L khi AO bão hòa. */
  return (mgL > MGL_SENSOR_MAX) ? MGL_SENSOR_MAX : mgL;
}

float MQ3_Mg100ml(float mgL)
{
  return mgL * BREATH_TO_BLOOD;
}

uint8_t MQ3_Level(float mgL)
{
  if (mgL < MGL_DETECT_MIN) return 0;
  if (mgL <= MGL_LEVEL1_MAX) return 1;
  if (mgL <= MGL_LEVEL2_MAX) return 2;
  return 3;
}

const char *MQ3_LevelText(uint8_t level)
{
  switch (level) {
    case 0:  return "KHÔNG PHÁT HIỆN";
    case 1:  return "MỨC 1 (≤ 0,25 mg/L)";
    case 2:  return "MỨC 2 (0,25–0,4 mg/L)";
    case 3:  return "MỨC 3 (> 0,4 mg/L)";
    default: return "--";
  }
}

float MQ3_LowThreshold(float voutClean)
{
  float t = voutClean * MQ3_LOW_THRESHOLD_GAIN;
  return (t < MQ3_LOW_THRESHOLD_MIN_V) ? MQ3_LOW_THRESHOLD_MIN_V : t;
}

uint8_t MQ3_BarPercent(float vout, float voutClean)
{
  float span = MQ3_VCC - voutClean;
  if (span <= 0.0f) return 0;
  float p = (vout - voutClean) / span * 100.0f;
  if (p < 0.0f) p = 0.0f;
  if (p > 100.0f) p = 100.0f;
  return (uint8_t)(p + 0.5f);
}
