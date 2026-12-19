/* main.h GIẢ LẬP chỉ để biên dịch thử (tests/arm_check). Dự án thật dùng main.h do CubeMX sinh. */
#ifndef __MAIN_H
#define __MAIN_H
#include "stm32f4xx_hal.h"
#include "app_types.h"
#define RC522_CS_Pin        GPIO_PIN_4
#define RC522_CS_GPIO_Port  GPIOE
#define RC522_RST_Pin       GPIO_PIN_3
#define RC522_RST_GPIO_Port GPIOE
void Error_Handler(void);
#endif
