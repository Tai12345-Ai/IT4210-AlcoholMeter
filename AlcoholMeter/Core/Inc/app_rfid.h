/**
 * @file    app_rfid.h
 * @brief   Driver tối giản cho MFRC522 (RC522) qua SPI bằng HAL: đọc UID 4 byte của thẻ
 *          ISO14443A (MIFARE Classic 1K/thẻ sinh viên). Nối dây theo slide chương 4:
 *          SCK=PE2, MISO=PE5, MOSI=PE6 (SPI4), CS=PE4 (RC522_CS), RST=PE3 (RC522_RST).
 */
#ifndef APP_RFID_H
#define APP_RFID_H

#include <stdint.h>
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { RFID_OK = 0, RFID_NOTAG, RFID_ERR } RfidStatus;

/**
 * @brief  Reset mềm và cấu hình RC522, bật anten.
 * @param  hspi  Handle SPI (hspi4)
 * @return Giá trị VersionReg (0x91/0x92 với chip thật, 0x88/0xB2/0x12 với một số bản clone;
 *         0x00 hoặc 0xFF nghĩa là nối dây sai / chưa cấp nguồn).
 */
uint8_t RFID_Init(SPI_HandleTypeDef *hspi);

/**
 * @brief  Kiểm tra có thẻ trong vùng đọc không; nếu có thì đọc UID và cho thẻ về HALT.
 * @param  uid  Mảng 4 byte nhận UID
 * @return RFID_OK nếu đọc được, RFID_NOTAG nếu không có thẻ, RFID_ERR nếu lỗi (CRC/BCC...)
 */
RfidStatus RFID_ReadUid(uint8_t uid[4]);

#ifdef __cplusplus
}
#endif
#endif /* APP_RFID_H */
