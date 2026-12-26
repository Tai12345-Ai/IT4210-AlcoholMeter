# MÁY THỔI NỒNG ĐỘ CỒN – STM32F429 + TouchGFX

Bài tập lớn môn Hệ nhúng (IT4210) – Đề tài 14 – Nhóm **pikachu**

> ⚠️ Thiết bị minh họa cho mục đích học tập, **không có giá trị pháp lý** để xác định nồng độ cồn.

## 1. GIỚI THIỆU

**Đề bài**

- Sử dụng STM32F429 và TouchGFX.
- Yêu cầu người dùng thổi hơi thở vào cảm biến MQ3 và quét thẻ nhân viên NFC 13.56MHz và module RC522.
- Hiển thị thông tin người dùng lên màn hình gồm: Mã thẻ, họ tên (ánh xạ cố định từ file txt với mã thẻ), thời điểm đo, mức độ cồn thô (lấy từ mức điện áp từ MQ03), mức cồn qui đổi theo thang ml/100ml (theo bảng qui đổi).
- Bấm nút B1 để kích hoạt một lượt đo nồng độ cồn. Nhưng để đo lượt tiếp theo, hãy đợi cho tới khi độ cồn thô xuống dưới ngưỡng thấp thì mới cho phép, và hiện ra trên màn hình thông tin cảnh báo nếu không thỏa mãn.
- Bấm và giữ nút B1 trong 3 giây để đưa thiết bị vào màn hình lịch sử, có thể xem được 3 lượt đo gần đây nhất. Bấm và giữ nút B1 lần nữa để quay trở về màn hình chính.

**Hướng tiếp cận**

- **FreeRTOS** chia hệ thống thành các task độc lập: đọc cảm biến (ADC + DMA), đọc thẻ (SPI), đọc nút bấm, máy trạng thái, và giao diện. Các task trao đổi dữ liệu qua **message queue**; biến dùng chung được bảo vệ bằng **mutex**.
- **TouchGFX** (mô hình Model–View–Presenter): `Model::tick()` nhận dữ liệu từ queue và đẩy lên màn hình.
- **Máy trạng thái** được tách khỏi phần cứng nên kiểm thử được trên PC (`tests/host`).

**Sản phẩm**

1. Quẹt thẻ RFID 13.56 MHz, hiện mã thẻ và họ tên (tra từ `data/users.txt`).
2. Bấm B1 để đo: thổi trong lượt đo 10 giây (MQ3 phản ứng chậm), hệ thống lấy giá trị đỉnh, hiện thời điểm đo, điện áp thô, mg/L khí thở, mg/100ml máu và mức vi phạm (đổi màu, LED xanh/đỏ).
3. Chỉ cho đo lượt tiếp theo khi cảm biến đã về dưới ngưỡng thấp; nếu chưa thì hiện cảnh báo.
4. Giữ B1 3 giây để mở màn lịch sử 3 lượt gần nhất (có thời điểm từ DS1307); giữ lần nữa để quay lại.
5. Thời gian thực từ DS1307 (có pin nuôi); log đầy đủ qua UART để hiệu chuẩn.

![Ảnh sản phẩm](docs/images/product.jpg)
<!-- TODO: chụp ảnh mạch thật, lưu vào docs/images/product.jpg -->

## 2. TÁC GIẢ

- Tên nhóm: **pikachu**
- Thành viên:

| STT | Họ tên | MSSV | Công việc |
|---|---|---|---|
| 1 | Trần Hoài Nam | 20230054 | Cấu hình CubeMX (`.ioc`), FreeRTOS (task, độ ưu tiên, queue, mutex), máy trạng thái, xử lý nút B1, lịch sử, tích hợp phần mềm |
| 2 | Vũ Tuấn Minh | 20230053 | Phần mềm đo: ADC + DMA, lọc, R0, công thức và bảng quy đổi, ngưỡng thấp, LED; driver DS1307 (I2C3, BCD) |
| 3 | Ngô Vũ Minh | 20230084 | Giao diện TouchGFX (2 màn hình, font tiếng Việt, MVP); driver RC522 (SPI4), ánh xạ thẻ từ `users.txt` |
| 4 | Đỗ Văn Tài | 20230062 | Phần cứng: sơ đồ nối dây, lắp mạch MQ3 / RC522 / DS1307 với kit, mạch chia áp cho đầu ra MQ3, nguồn cấp; nạp và kiểm thử trên mạch thật (biến trở, hơi cồn, thẻ, giờ DS1307); quản lý GitHub, ảnh và video |

## 3. MÔI TRƯỜNG HOẠT ĐỘNG

- Kit: **STM32F429I-DISC1** (STM32F429ZIT6, LCD 2.4" 240×320 cảm ứng, SDRAM 8 MB)
- Công cụ: STM32CubeMX 6.17.0, STM32CubeIDE 2.0.0, TouchGFX Designer 4.26.1, STM32Cube FW_F4 1.28.3, FreeRTOS (CMSIS-RTOS v2)

| STT | Tên linh kiện | Ý nghĩa |
|---|---|---|
| 1 | Module cảm biến cồn MQ3 | Đo nồng độ cồn trong hơi thở (đầu ra analog) |
| 2 | Module RFID RC522 13.56 MHz + thẻ | Định danh người đo |
| 3 | Module RTC DS1307 (Tiny RTC) + pin CR2032 | Thời gian thực cho thời điểm đo |
| 4 | 2 điện trở 10 kΩ | Chia áp đầu ra MQ3 (5V) xuống mức ADC đo được (0–3V) |
| 5 | Nút B1, LED PG13/PG14, LCD cảm ứng (có sẵn trên kit) | Điều khiển và hiển thị |

## 4. SƠ ĐỒ SCHEMATIC

| STM32F429 | Module ngoại vi | Ghi chú |
|---|---|---|
| PC3 (ADC1_IN13) | MQ3 AO (qua chia áp 10k/10k) | V_PC3 = 1/2 × V_AO |
| 5V / GND | MQ3 VCC / GND | |
| PE2 (SPI4_SCK) | RC522 SCK | |
| PE5 (SPI4_MISO) | RC522 MISO | |
| PE6 (SPI4_MOSI) | RC522 MOSI | |
| PE4 (GPIO) | RC522 SDA (CS) | |
| PE3 (GPIO) | RC522 RST | |
| 3V / GND | RC522 3.3V / GND | Không cấp 5V |
| PA8 (I2C3_SCL) | DS1307 SCL | Chung bus với cảm ứng STMPE811 (0x41); DS1307 = 0x68 |
| PC9 (I2C3_SDA) | DS1307 SDA | |
| 5V / GND | DS1307 VCC / GND | |
| PA0 | Nút B1 (trên kit) | |
| PG13 / PG14 | LED xanh / đỏ (trên kit) | |
| PA9 / PA10 (USART1) | ST-LINK Virtual COM | Log 115200 baud |

![Sơ đồ nối dây](docs/images/wiring.png)

## 5. TÍCH HỢP HỆ THỐNG

**Phần cứng:** STM32F429 là trung tâm; MQ3 (analog → ADC1 + DMA), RC522 (SPI4), DS1307 (I2C3), LCD và cảm ứng trên kit (LTDC, SPI5, I2C3), nút B1 và LED (GPIO), PC (USART1).

**Phần mềm (FreeRTOS):**

```
 [ADC1+DMA] ──► SensorTask ──(mutex)──────────────────────────┐
 [RC522/SPI4] ─► RfidTask ───┐                                 │
 [B1/PA0] ────► ButtonTask ──┼──► appEventQueue ──► AppTask ◄──┘ (máy trạng thái)
                                                      │ uiQueue
                                                      ▼
                                   GUI_Task (TouchGFX): Model::tick() ─► Presenter ─► View
                                                        └─ đọc DS1307 mỗi 1 s (I2C3)
```

| Task | Ưu tiên | Stack (word) | Chu kỳ | Nhiệm vụ |
|---|---|---|---|---|
| ButtonTask | AboveNormal | 256 | 10 ms | Chống dội phím; nhấn ngắn / giữ 3 s |
| SensorTask | AboveNormal | 512 | 50 ms | Trung bình 64 mẫu ADC, lọc EMA, lưu đỉnh |
| AppTask | Normal | 512 | theo sự kiện | Máy trạng thái, lịch sử, LED, log |
| GUI_Task | Normal | (template) | ~60 Hz | TouchGFX, cảm ứng, DS1307 |
| RfidTask | BelowNormal | 512 | 200 ms | Đọc UID qua SPI4 |
| defaultTask | Low | 128 | – | – |

**Máy trạng thái:** `WARMUP (60 s, hiệu chuẩn R0) → IDLE → (quẹt thẻ) CARD_OK → (B1, dưới ngưỡng) MEASURING (10 s) → RESULT (10 s) → IDLE`; giữ B1 3 s để bật/tắt màn lịch sử (không áp dụng khi đang đo).

**Quy đổi MQ3:** `V_AO = ADC/4095 × 3,0 × 2` → `Rs = RL(5 − V)/V` → `R0 = Rs_sạch/60` → `mg/L = A·(Rs/R0)^B` → `mg/100ml = 200 × mg/L` (theo quy định: 0,25 mg/L khí thở = 50 mg/100ml máu). `mg/L` chặn trên ở 10 (dải đo của MQ-3).

| Khí thở (mg/L) | Máu (mg/100ml) | Mức |
|---|---|---|
| < 0,05 | – | Không phát hiện |
| ≤ 0,25 | ≤ 50 | Mức 1 |
| 0,25–0,40 | 50–80 | Mức 2 |
| > 0,40 | > 80 | Mức 3 |

<!-- TODO: thêm bảng hiệu chuẩn thực tế (RL đo được, A, B sau khi fit) -->

**Cấu trúc thư mục**

```
firmware/Core/{Inc,Src}/app_*.{h,c}   Code ứng dụng (chép vào dự án bằng tools/copy_to_project.ps1)
firmware/TouchGFX/gui/                Model, View, Presenter
data/users.txt                        UID thẻ -> họ tên
tools/gen_users.py                    Sinh app_users_db.c từ users.txt
tools/set_time.ps1                    Đặt giờ DS1307 từ máy tính qua USB
tests/host/                           Kiểm thử logic trên PC (gcc)
tests/arm_check/                      Biên dịch thử bằng arm-none-eabi-gcc
AlcoholMeter/                         Dự án CubeMX + TouchGFX (mở bằng STM32CubeIDE để build và nạp)
```

**Build và nạp từ bản clone**

Thư viện TouchGFX và code giao diện sinh tự động không nằm trong git, nên phải sinh lại trước khi build:

1. Mở `AlcoholMeter/TouchGFX/AlcoholMeter.touchgfx` bằng **TouchGFX Designer 4.26.1**, bấm **Generate Code** (F4).
2. Trong **STM32CubeIDE 2.0.0**: *File → Import → Existing Projects into Workspace*, chọn thư mục `AlcoholMeter/STM32CubeIDE`.
3. Build (Ctrl+B), cắm kit rồi Run.

**Đặt giờ cho DS1307:** cắm kit vào máy tính, đóng các cửa sổ đang mở cổng COM của kit, rồi chạy

```
powershell -ExecutionPolicy Bypass -File tools\set_time.ps1
```

Script gửi `T=YYYY-MM-DD HH:MM:SS` qua ST-LINK Virtual COM; kit ghi giờ vào DS1307. Chỉ cần làm khi DS1307 mất giờ (hết pin).

## 6. ĐẶC TẢ HÀM

```c
/**
 * Quy đổi điện trở cảm biến sang nồng độ cồn khí thở.
 * @param rs  Điện trở cảm biến hiện tại (kOhm)
 * @param r0  Điện trở chuẩn, hiệu chuẩn trong không khí sạch (kOhm)
 * @return    mg/L, chặn trên ở 10; dưới 0,05 mg/L được xếp mức "không phát hiện"
 */
float MQ3_MgL(float rs, float r0);

/**
 * Đọc UID thẻ ISO14443A: REQA -> ANTICOLLISION -> kiểm tra BCC -> HALT.
 * @param uid  Mảng 4 byte nhận UID
 * @return     RFID_OK / RFID_NOTAG / RFID_ERR
 */
RfidStatus RFID_ReadUid(uint8_t uid[4]);

/**
 * Đọc thời gian từ DS1307 (thanh ghi 0x00–0x06, định dạng BCD) qua I2C3.
 * @param t  Nhận giờ, phút, giây, ngày, tháng, năm
 * @return   0 nếu thành công
 */
int DS1307_GetTime(DateTime_t *t);

/**
 * Xử lý một sự kiện (nhấn ngắn, giữ 3 s, quẹt thẻ) của máy trạng thái.
 * @param e     Sự kiện từ appEventQueue
 * @param now   Thời điểm hiện tại (ms)
 * @param vNow  Điện áp MQ3 hiện tại (V), dùng để kiểm tra ngưỡng thấp
 * @return      Cờ hành động ACT_* (cập nhật giao diện, bắt đầu đo, chuyển màn...)
 */
uint32_t Fsm_OnEvent(Fsm_t *f, const AppEvent_t *e, uint32_t now, float vNow);

/** Tra họ tên theo UID trong bảng sinh từ data/users.txt; NULL nếu thẻ lạ. */
const char *Users_Lookup(const uint8_t uid[4]);
```

## 7. KẾT QUẢ

<!-- TODO: ảnh từng màn hình kèm chú thích + link video demo -->

| Màn hình | Mô tả |
|---|---|
| ![](docs/images/screen_idle.jpg) | Chờ quẹt thẻ |
| ![](docs/images/screen_result.jpg) | Kết quả đo |
| ![](docs/images/screen_warning.jpg) | Cảnh báo cảm biến chưa về ngưỡng |
| ![](docs/images/screen_history.jpg) | Lịch sử 3 lượt đo |

Video demo: TODO

**Kiểm thử:** `bash tests/host/run.sh` (kiểm thử logic trên PC) · `bash tests/arm_check/run.sh` (biên dịch thử cho Cortex-M4).

**Hạn chế và hướng phát triển:** MQ3 bị ảnh hưởng bởi độ ẩm và nhiệt độ, và cần làm nóng; hệ số quy đổi chỉ fit từ datasheet. Hướng phát triển: lưu lịch sử vào NVRAM của DS1307, cập nhật danh sách thẻ qua UART.
