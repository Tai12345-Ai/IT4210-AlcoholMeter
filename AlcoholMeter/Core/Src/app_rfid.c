/**
 * @file    app_rfid.c
 * @brief   Driver MFRC522 qua SPI (xem app_rfid.h). Tham khảo datasheet NXP MFRC522.
 *
 *  Giao thức SPI của MFRC522: byte địa chỉ = (reg << 1) & 0x7E, bit 7 = 1 khi ĐỌC.
 *  Trình tự đọc UID (ISO14443A): REQA (7 bit) -> ANTICOLLISION (0x93 0x20) -> HALT.
 */
#include "app_rfid.h"
#include <string.h>

/* ---- Thanh ghi ---- */
#define REG_COMMAND      0x01
#define REG_COMIEN       0x02
#define REG_COMIRQ       0x04
#define REG_DIVIRQ       0x05
#define REG_ERROR        0x06
#define REG_FIFODATA     0x09
#define REG_FIFOLEVEL    0x0A
#define REG_CONTROL      0x0C
#define REG_BITFRAMING   0x0D
#define REG_COLL         0x0E
#define REG_MODE         0x11
#define REG_TXCONTROL    0x14
#define REG_TXASK        0x15
#define REG_CRCRESULT_H  0x21
#define REG_CRCRESULT_L  0x22
#define REG_TMODE        0x2A
#define REG_TPRESCALER   0x2B
#define REG_TRELOAD_H    0x2C
#define REG_TRELOAD_L    0x2D
#define REG_VERSION      0x37

/* ---- Lệnh của MFRC522 ---- */
#define CMD_IDLE         0x00
#define CMD_CALCCRC      0x03
#define CMD_TRANSCEIVE   0x0C
#define CMD_SOFTRESET    0x0F

/* ---- Lệnh gửi tới thẻ (PICC) ---- */
#define PICC_REQA        0x26
#define PICC_ANTICOLL1   0x93
#define PICC_HALT        0x50

static SPI_HandleTypeDef *s_spi;

static inline void csLow(void)  { HAL_GPIO_WritePin(RC522_CS_GPIO_Port, RC522_CS_Pin, GPIO_PIN_RESET); }
static inline void csHigh(void) { HAL_GPIO_WritePin(RC522_CS_GPIO_Port, RC522_CS_Pin, GPIO_PIN_SET); }

static void wr(uint8_t reg, uint8_t val)
{
  uint8_t tx[2] = { (uint8_t)((reg << 1) & 0x7E), val };
  csLow();
  HAL_SPI_Transmit(s_spi, tx, 2, 10);
  csHigh();
}

static uint8_t rd(uint8_t reg)
{
  uint8_t tx[2] = { (uint8_t)(((reg << 1) & 0x7E) | 0x80), 0x00 };
  uint8_t rx[2] = { 0, 0 };
  csLow();
  HAL_SPI_TransmitReceive(s_spi, tx, rx, 2, 10);
  csHigh();
  return rx[1];
}

static void setBits(uint8_t reg, uint8_t mask)   { wr(reg, rd(reg) | mask); }
static void clearBits(uint8_t reg, uint8_t mask) { wr(reg, rd(reg) & (uint8_t)~mask); }

/**
 * @brief  Gửi dữ liệu tới thẻ và nhận phản hồi (lệnh Transceive).
 * @param  txBits  Số bit hợp lệ ở byte cuối (0 = đủ 8 bit) – REQA chỉ có 7 bit
 * @param  rxLen   [in] kích thước rx, [out] số byte nhận được
 * @param  rxBits  [out] tổng số bit nhận được (có thể NULL)
 */
static RfidStatus transceive(const uint8_t *tx, uint8_t txLen, uint8_t txBits,
                             uint8_t *rx, uint8_t *rxLen, uint16_t *rxBits)
{
  wr(REG_COMMAND, CMD_IDLE);
  wr(REG_COMIRQ, 0x7F);                 /* xóa mọi cờ ngắt */
  wr(REG_FIFOLEVEL, 0x80);              /* xóa FIFO        */
  for (uint8_t i = 0; i < txLen; i++) wr(REG_FIFODATA, tx[i]);
  wr(REG_BITFRAMING, txBits & 0x07);
  wr(REG_COMMAND, CMD_TRANSCEIVE);
  setBits(REG_BITFRAMING, 0x80);        /* StartSend */

  /* Chờ RxIRq (0x20) | IdleIRq (0x10), hoặc TimerIRq (0x01) = hết giờ (~15 ms) */
  uint32_t t0 = HAL_GetTick();
  uint8_t irq;
  do {
    irq = rd(REG_COMIRQ);
    if (irq & 0x30) break;
    if (irq & 0x01) { clearBits(REG_BITFRAMING, 0x80); return RFID_NOTAG; }
  } while (HAL_GetTick() - t0 < 40);
  clearBits(REG_BITFRAMING, 0x80);
  if (!(irq & 0x30)) return RFID_NOTAG;

  if (rd(REG_ERROR) & 0x1B) return RFID_ERR;   /* BufferOvfl | CollErr | ParityErr | ProtocolErr */

  uint8_t n = rd(REG_FIFOLEVEL);
  if (n == 0) return RFID_ERR;
  uint8_t last = rd(REG_CONTROL) & 0x07;
  if (rxBits) *rxBits = (uint16_t)(last ? (n - 1) * 8 + last : n * 8);
  if (n > *rxLen) n = *rxLen;
  for (uint8_t i = 0; i < n; i++) rx[i] = rd(REG_FIFODATA);
  *rxLen = n;
  return RFID_OK;
}

static RfidStatus calcCrc(const uint8_t *data, uint8_t len, uint8_t crc[2])
{
  wr(REG_COMMAND, CMD_IDLE);
  wr(REG_DIVIRQ, 0x04);                 /* xóa CRCIRq */
  wr(REG_FIFOLEVEL, 0x80);
  for (uint8_t i = 0; i < len; i++) wr(REG_FIFODATA, data[i]);
  wr(REG_COMMAND, CMD_CALCCRC);
  uint32_t t0 = HAL_GetTick();
  while (!(rd(REG_DIVIRQ) & 0x04)) {
    if (HAL_GetTick() - t0 > 10) return RFID_ERR;
  }
  wr(REG_COMMAND, CMD_IDLE);
  crc[0] = rd(REG_CRCRESULT_L);
  crc[1] = rd(REG_CRCRESULT_H);
  return RFID_OK;
}

static void haltCard(void)
{
  uint8_t buf[4] = { PICC_HALT, 0x00, 0, 0 };
  uint8_t dummy[4], n = sizeof dummy;
  if (calcCrc(buf, 2, &buf[2]) != RFID_OK) return;
  (void)transceive(buf, 4, 0, dummy, &n, NULL);  /* thẻ không trả lời HALT: bình thường */
}

static void selectAndHalt(const uint8_t uidBcc[5])
{
  /* SELECT CL1 (ISO 14443-3A): chuyển thẻ từ READY -> ACTIVE trước khi gửi HALT */
  uint8_t sel[9];
  sel[0] = PICC_ANTICOLL1;
  sel[1] = 0x70;
  memcpy(&sel[2], uidBcc, 5);
  if (calcCrc(sel, 7, &sel[7]) == RFID_OK) {
    uint8_t sak[4], n = sizeof sak;
    (void)transceive(sel, 9, 0, sak, &n, NULL);
  }
  haltCard();
}

uint8_t RFID_Init(SPI_HandleTypeDef *hspi)
{
  s_spi = hspi;
  csHigh();
  HAL_GPIO_WritePin(RC522_RST_GPIO_Port, RC522_RST_Pin, GPIO_PIN_RESET);
  HAL_Delay(2);
  HAL_GPIO_WritePin(RC522_RST_GPIO_Port, RC522_RST_Pin, GPIO_PIN_SET);
  HAL_Delay(5);

  wr(REG_COMMAND, CMD_SOFTRESET);
  HAL_Delay(50);

  /* Timer: TPrescaler = 0xD3E -> f_timer ≈ 2 kHz; reload 30 -> ~15 ms timeout */
  wr(REG_TMODE, 0x8D);
  wr(REG_TPRESCALER, 0x3E);
  wr(REG_TRELOAD_L, 30);
  wr(REG_TRELOAD_H, 0);
  wr(REG_TXASK, 0x40);                  /* điều chế 100% ASK */
  wr(REG_MODE, 0x3D);                   /* CRC preset 0x6363 */

  if ((rd(REG_TXCONTROL) & 0x03) != 0x03) setBits(REG_TXCONTROL, 0x03);  /* bật anten */
  return rd(REG_VERSION);
}

RfidStatus RFID_ReadUid(uint8_t uid[4])
{
  uint8_t buf[5], n;
  uint16_t bits;

  /* 1) REQA (7 bit) -> thẻ trả lời ATQA 2 byte */
  uint8_t req = PICC_REQA;
  n = sizeof buf;
  RfidStatus st = transceive(&req, 1, 7, buf, &n, &bits);
  if (st != RFID_OK) return st;
  if (bits != 16) return RFID_ERR;

  /* 2) Anticollision cascade level 1 -> 4 byte UID + 1 byte BCC */
  uint8_t ac[2] = { PICC_ANTICOLL1, 0x20 };
  wr(REG_COLL, 0x80);                   /* ValuesAfterColl = 1 */
  n = sizeof buf;
  st = transceive(ac, 2, 0, buf, &n, NULL);
  if (st != RFID_OK) return st;
  if (n != 5) return RFID_ERR;
  if ((uint8_t)(buf[0] ^ buf[1] ^ buf[2] ^ buf[3]) != buf[4]) return RFID_ERR;  /* BCC */

  memcpy(uid, buf, 4);
  selectAndHalt(buf);                   /* SELECT -> HALT để lần quét sau không đọc lại ngay */
  return RFID_OK;
}
