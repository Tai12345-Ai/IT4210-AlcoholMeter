# KẾ HOẠCH & HƯỚNG DẪN TRIỂN KHAI BTL – HỆ NHÚNG IT4210

**Đề tài 14: Máy thổi nồng độ cồn** · Nhóm **pikachu** · Kit **STM32F429I-DISC1** (S/N A203201748)
Linh kiện mượn: **MQ3** (cảm biến cồn), **RC522** (RFID 13.56 MHz), **DS1307** (đồng hồ thời gian thực, module Tiny RTC)
Bảo vệ: **28–31/12/2026**, phòng **803-B1** · Thời gian làm: **7 ngày** (xem mục 10)

---

## Mục lục

0. [Việc phải làm ngay](#0-việc-phải-làm-ngay)
1. [Yêu cầu đề bài](#1-yêu-cầu-đề-bài)
2. [Công cụ cần cài](#2-công-cụ-cần-cài)
3. [Phần cứng: nối chân và lưu ý điện](#3-phần-cứng-nối-chân-và-lưu-ý-điện)
4. [Thiết kế phần mềm](#4-thiết-kế-phần-mềm)
5. [Pipeline tổng thể và quy tắc "không mất code"](#5-pipeline-tổng-thể-và-quy-tắc-không-mất-code)
6. [Hướng dẫn chi tiết từng bước](#6-hướng-dẫn-chi-tiết-từng-bước)
7. [Code đã viết sẵn](#7-code-đã-viết-sẵn-thư-mục-firmware)
8. [Git: nhánh, người sở hữu file, xử lý khi generate làm mất code](#8-git-nhánh-người-sở-hữu-file-xử-lý-khi-generate-làm-mất-code)
9. [Phân công](#9-phân-công)
10. [Tiến độ 7 ngày](#10-tiến-độ-7-ngày)
11. [Khung README.md nộp cho thầy](#11-khung-readmemd-nộp-cho-thầy)
12. [Rủi ro](#12-rủi-ro)
13. [Câu hỏi ôn khi bảo vệ](#13-câu-hỏi-ôn-khi-bảo-vệ)
14. [Tài liệu tham khảo](#14-tài-liệu-tham-khảo)

---

## 0. Việc phải làm ngay

- [ ] Tạo repo GitHub (fork từ `neittien0110/ProjectSample` như mẫu của thầy), thêm 4 thành viên làm collaborator.
- [ ] **Điền link GitHub vào sheet `175676-IT4210`** ở dòng của nhóm pikachu.
- [ ] **Đăng ký giờ bảo vệ** ở sheet "Đăng kí giờ" (viết tên nhóm vào ô trống).
- [ ] **Cả 4 người cài công cụ ở mục 2, dùng CÙNG phiên bản.** Đây là điều kiện bắt buộc, nếu lệch phiên bản thì file `.ioc` và `.touchgfx` sẽ bị đổi định dạng khi mở và gây conflict.
- [ ] **Cắm điện cho MQ3 chạy liên tục 24 giờ** (burn-in) trước ngày 1.
- [ ] Chuẩn bị: 2 điện trở 10 kΩ (mạch chia áp), dây cắm, pin CR2032 cho DS1307, ít nhất 2 thẻ RFID, đồng hồ vạn năng.

---

## 1. Yêu cầu đề bài

Trích từ sheet "Đề tài chi tiết", mục 14:

1. Sử dụng STM32F429 và **TouchGFX**.
2. Người dùng **thổi vào MQ3** và **quét thẻ NFC 13.56 MHz** bằng **RC522**.
3. Màn hình hiển thị: **mã thẻ**, **họ tên** (ánh xạ cố định từ file txt theo mã thẻ), **thời điểm đo**, **mức cồn thô** (điện áp MQ3), **mức cồn quy đổi theo thang ml/100ml** (theo bảng quy đổi).
4. **Bấm B1** để bắt đầu một lượt đo. Lượt tiếp theo chỉ được đo khi mức cồn thô đã **xuống dưới ngưỡng thấp**; nếu chưa thì hiện **cảnh báo**.
5. **Giữ B1 3 giây** → vào màn hình **lịch sử** (3 lượt gần nhất). Giữ B1 lần nữa → về màn hình chính.

Yêu cầu chung của môn học: nộp **link GitHub** gồm mã nguồn và **README.md** theo mẫu `README.HENHUNG.md`, trong đó có **phân chia công việc**. Khi bảo vệ, thầy hỏi từng người.

---

## 2. Công cụ cần cài

| Công cụ | Dùng để làm gì | Lấy ở đâu / ghi chú |
|---|---|---|
| **TouchGFX Designer 4.26.1** | Kéo thả giao diện, chạy thử trên PC (simulator), **sinh code giao diện** | **File cài đã có sẵn trong gói X-CUBE-TOUCHGFX**: `%USERPROFILE%\STM32Cube\Repository\Packs\STMicroelectronics\X-CUBE-TOUCHGFX\4.26.1\Utilities\PC_Software\TouchGFXDesigner\TouchGFX-4.26.1.msi`. Chỉ chạy trên Windows. |
| **STM32CubeMX** (bản cài riêng) | Cấu hình chân, ngoại vi, FreeRTOS (task, queue, độ ưu tiên), **sinh code khởi tạo** | st.com. Từ STM32CubeIDE 2.0, CubeMX không còn tích hợp sẵn trong IDE, nên cả nhóm **thống nhất dùng CubeMX bản cài riêng**. |
| **X-CUBE-TOUCHGFX** (gói phần mềm trong CubeMX) | Cầu nối giữa CubeMX và TouchGFX | Trong CubeMX: *Help → Manage embedded software packages → STMicroelectronics → X-CUBE-TOUCHGFX*. **Phiên bản gói phải trùng phiên bản TouchGFX Designer.** |
| **STM32Cube FW_F4** | Thư viện HAL cho dòng F4 | CubeMX tự hỏi tải khi generate lần đầu. |
| **STM32CubeIDE** | Viết code, build, nạp, debug | st.com |
| **ST-LINK driver** (STSW-LINK009) | Nạp, debug và cổng COM ảo | Thường được cài cùng CubeIDE. Nếu Device Manager không nhận kit thì cài riêng. |
| STM32CubeProgrammer (tùy chọn) | Xóa chip, nạp file `.elf`/`.hex` khi IDE lỗi | st.com |
| **Tera Term / PuTTY / Hercules** | Xem log UART (115200 8N1) | Chọn cổng "STMicroelectronics STLink Virtual COM Port" |
| **Git + GitHub Desktop** (hoặc dòng lệnh) | Quản lý mã nguồn theo nhánh | git-scm.com, desktop.github.com |
| **Python 3** | Chạy script sinh danh sách thẻ từ `users.txt` | python.org |
| draw.io / Fritzing | Vẽ sơ đồ nối dây, sơ đồ khối cho README | |
| Đồng hồ vạn năng | Đo điện áp và điện trở tải RL của MQ3 | |

**Phiên bản nhóm dùng** (đã kiểm tra trên máy lập kế hoạch ngày 12/12): **STM32CubeMX 6.17.0 · STM32CubeIDE 2.0.0 · X-CUBE-TOUCHGFX 4.26.1 · TouchGFX Designer 4.26.1 · FW_F4 1.28.3.** 3 thành viên còn lại cài đúng các bản này. Với TouchGFX Designer, chép file `TouchGFX-4.26.1.msi` qua USB hoặc Drive để cài cho nhanh.

**Kiểm tra phiên bản** (ghi vào README):
- TouchGFX Designer: *Help → About*
- CubeMX: *Help → About*
- X-CUBE-TOUCHGFX: *Manage embedded software packages*

Ba con số này cả nhóm phải giống nhau, và phiên bản gói X-CUBE-TOUCHGFX phải bằng phiên bản Designer.

**Đường dẫn dự án không dấu, không dấu cách**, ví dụ `D:\BTL\BTL-He_nhung\AlcoholMeter`. TouchGFX và GCC hay lỗi với đường dẫn có tiếng Việt hoặc dấu cách.

---

## 3. Phần cứng: nối chân và lưu ý điện

### 3.1 Bảng nối chân

Đã đối chiếu với schematic MB1075 và slide của thầy.

| STM32F429 | Ngoại vi | Cấu hình trong CubeMX | Ghi chú |
|---|---|---|---|
| **PC3** | MQ3 – AO (qua mạch chia áp) | ADC1_IN13 | Chân trống trên kit; slide chương 5 cũng dùng chân này |
| 5V / GND | MQ3 – VCC / GND | – | Dây nung cần 5V, khoảng 150 mA |
| **PE2** | RC522 – SCK | SPI4_SCK | Theo slide chương 4 |
| **PE5** | RC522 – MISO | SPI4_MISO | |
| **PE6** | RC522 – MOSI | SPI4_MOSI | |
| **PE4** | RC522 – SDA (chân CS) | GPIO_Output, mặc định High, label `RC522_CS` | |
| **PE3** | RC522 – RST | GPIO_Output, mặc định High, label `RC522_RST` | |
| **3V** / GND | RC522 – 3.3V / GND | – | **Không cấp 5V cho RC522** |
| **PA8** | DS1307 – SCL | I2C3_SCL (template đã có sẵn) | Chung bus với chip cảm ứng trên kit (`MB1075E` Rev E dùng **SX8651** địa chỉ `0x48`; Rev D cũ dùng STMPE811 `0x41`). DS1307 có địa chỉ `0x68` nên không trùng. |
| **PC9** | DS1307 – SDA | I2C3_SDA (template đã có sẵn) | |
| 5V / GND | DS1307 – VCC / GND | – | DS1307 cần 4,5–5,5V |
| **PA0** | Nút B1 (có sẵn trên kit) | GPIO_Input, label `B1` | Nhấn = mức 1 |
| **PG13 / PG14** | LED xanh / LED đỏ (có sẵn) | GPIO_Output | Xanh: đạt. Đỏ: có cồn hoặc cảnh báo. |
| PA9 / PA10 | Log ra PC qua USART1 | USART1 Asynchronous, 115200 | Đi qua cổng COM ảo của ST-LINK |

**Không dùng SPI5 (PF7/PF8/PF9) cho RC522.** SPI5 là bus của màn LCD và con quay hồi chuyển.

### 3.2 Ba lỗi điện có thể làm hỏng linh kiện

1. **Kit chạy ADC ở 3V (đo được 0–3V), trong khi chân AO của MQ3 có thể lên gần 5V.** Phải dùng mạch chia áp: `AO → 10 kΩ → PC3 → 10 kΩ → GND`, khi đó V_PC3 = 1/2 × V_AO (tối đa 2,5V). Trong code nhân ngược lại với 2. **Đo bằng đồng hồ trước khi cắm vào kit.**
2. **RC522 chỉ cấp 3,3V.**
3. **Module Tiny RTC có điện trở kéo lên 5V trên SDA/SCL (`R2`, `R3`) và mạch sạc pin 5V (`D1`, `R4`, `R5`, `R6`).**
   - Bus I2C3 đã có sẵn điện trở kéo lên 3V (`R29`, `R30` = 4,7 kΩ) trên kit `MB1075E` dùng chung với chip cảm ứng SX8651 → nên **tháo 2 điện trở kéo lên `R2`, `R3` trên module** (DS1307 vẫn nhận đúng mức logic 3V).
   - Mạch Tiny RTC mặc định có mạch sạc nhỏ giọt 5V cho pin sạc `LIR2032`. Nếu dùng pin không sạc **`CR2032`** (như pin đang gắn trên module của nhóm) thì **cần ngắt mạch sạc** (gỡ `D1`, `R5`, gỡ `R4` và nối tắt `R6`) hoặc tháo pin khi cấp nguồn 5V; nếu không pin có thể nóng/hỏng và `VBAT > 3,5V` sẽ làm DS1307 khóa giao tiếp I2C.

---

## 4. Thiết kế phần mềm

### 4.1 Kiến trúc FreeRTOS

```
 [ADC1 + DMA, buffer vòng] ─► SensorTask ──(biến dùng chung, có mutex)──┐
 [RC522 / SPI4] ───────────► RfidTask ────┐                             │
 [B1 / PA0] ───────────────► ButtonTask ──┼─► appEventQueue ─► AppTask ◄┘
                                          │                 (máy trạng thái)
                                          │                      │ uiQueue
                                          │                      ▼
                                          │              GUI_Task (TouchGFX)
                                          │               Model::tick():
                                          │                - đọc uiQueue → Presenter → View
                                          │                - đọc DS1307 mỗi 1 s (I2C3)
```

Đây đúng là phương án trong slide chương 6, mục "Backend communication": một task riêng giao tiếp phần cứng và đẩy dữ liệu sang TouchGFX qua queue của FreeRTOS.

**DS1307 được đọc trong GUI_Task** vì chip cảm ứng cũng dùng I2C3 và được đọc trong chính task này. Khi chỉ có một task dùng bus I2C3 thì không bao giờ xảy ra tranh chấp bus.

### 4.2 Bảng task và độ ưu tiên (cấu hình trong CubeMX, xem mục 6.3.4)

| Task | Hàm (entry) | Độ ưu tiên | Stack (word) | Chu kỳ | Nhiệm vụ |
|---|---|---|---|---|---|
| defaultTask | `StartDefaultTask` | **Low** | 128 | 500 ms | Nháy LED để biết hệ thống còn chạy (có thể bỏ) |
| **GUI_Task** | `TouchGFX_Task` | **Normal** | **giữ nguyên giá trị của template** (≥ 4096) | khoảng 60 Hz | TouchGFX: vẽ giao diện, đọc cảm ứng, đọc RTC |
| **ButtonTask** | `StartButtonTask` | **AboveNormal** | 256 | 10 ms | Chống dội phím; phát `BTN_SHORT` hoặc `BTN_LONG` |
| **SensorTask** | `StartSensorTask` | **AboveNormal** | 512 | 50 ms | Tính trung bình ADC, lưu đỉnh khi đang đo |
| **AppTask** | `StartAppTask` | **Normal** | 512 | chờ sự kiện | Máy trạng thái, lịch sử, LED, log UART |
| **RfidTask** | `StartRfidTask` | **BelowNormal** | 512 | 200 ms | Đọc UID qua SPI4 (chậm, không gấp) |

**Lý do chọn như vậy:**
- **ButtonTask và SensorTask** có công việc ngắn, cần đúng nhịp thời gian, nên ưu tiên cao để không bị giao diện chiếm CPU.
- **RfidTask** chạy SPI lâu và không cần gấp, nên ưu tiên thấp.
- **GUI_Task và AppTask** để mức Normal.
- **Mọi task đều phải có lệnh chờ** (`osDelay` hoặc `osMessageQueueGet` có timeout). Nếu một task ưu tiên cao chạy vòng lặp liên tục không chờ, các task thấp hơn sẽ không bao giờ được chạy (bị "đói" CPU), đúng như slide chương 6 về lập lịch preemptive.

**Queue và mutex:**

| Tên | Loại | Số phần tử × kiểu | Chiều dữ liệu |
|---|---|---|---|
| `appEventQueue` | Queue | 8 × `AppEvent_t` | Button / Rfid → App |
| `uiQueue` | Queue | 4 × `UiMsg_t` | App → GUI (Model) |
| `sensorMutex` | Mutex | – | Bảo vệ biến `g_sensor` dùng chung (Sensor ghi, App đọc) |

### 4.3 Máy trạng thái (AppTask)

```
WARMUP (60 s sau khi bật nguồn; hiện thanh tiến trình)
   │
   ▼
IDLE: "Quẹt thẻ nhân viên"  ◄─────────────────────────────┐
   │ EVT_CARD (tìm UID → họ tên)                          │
   ▼                                                      │
CARD_OK: hiện UID + tên, "Bấm B1 để đo"                   │
   │ EVT_BTN_SHORT                                        │
   ├── raw ≥ NGƯỠNG_THẤP → cảnh báo "Cảm biến chưa sạch,  │
   │                        vui lòng chờ…" (về CARD_OK)   │
   ▼ raw < NGƯỠNG_THẤP                                    │
MEASURING: đếm ngược 10 s "Hãy thổi đều…", lấy đỉnh     │
   ▼                                                      │
RESULT: UID, tên, giờ, V thô, mg/L, mg/100ml, mức phạt    │
        → lưu lịch sử, bật LED; sau 10 s ──────────────────┘

EVT_BTN_LONG (ở mọi trạng thái trừ MEASURING) ⇄ màn HISTORY
```

- Bấm B1 khi chưa quẹt thẻ: hiện "Chưa quẹt thẻ".
- Thẻ không có trong danh sách: hiện "Không rõ" kèm UID, vẫn cho đo.
- `NGƯỠNG_THẤP` = `V_sạch × 1,1`, với `V_sạch` đo lúc kết thúc WARMUP.

### 4.4 Quy đổi MQ3 → nồng độ cồn

1. `V_AO = adc / 4095 × 3,0 × 2` (nhân 2 để bù mạch chia áp).
2. `Rs = RL × (5 − V_AO) / V_AO`. **Đo RL trên module bằng đồng hồ vạn năng**, thường là 1 kΩ hoặc 10 kΩ.
3. **Hiệu chuẩn R0** trong không khí sạch: theo datasheet, Rs/R0 khoảng 60 khi không có cồn, nên `R0 = Rs_sạch / 60`. Đo R0 khi kết thúc WARMUP.
4. `mg/L hơi thở = A × (Rs/R0)^B`. Giá trị tham khảo: A khoảng 0,4, B khoảng −1,5. **Lấy khoảng 8 điểm trên đồ thị trong datasheet MQ-3 rồi fit lại bằng Excel.**
5. Đổi sang máu: `mg/100ml = 200 × mg/L` (khớp quy định: 0,25 mg/L = 50 mg/100ml). Phân mức theo quy định Việt Nam:

| Hơi thở (mg/L) | Máu (mg/100ml) | Mức | LED |
|---|---|---|---|
| 0 | 0 | Không có cồn | Xanh |
| 0 < x ≤ 0,25 | ≤ 50 | Mức 1 | Đỏ |
| 0,25 < x ≤ 0,40 | 50–80 | Mức 2 | Đỏ |
| > 0,40 | > 80 | Mức 3 | Đỏ nháy |

⚠️ Đề ghi đơn vị **"ml/100ml"** nhưng không rõ ý. **Hỏi lại thầy**; trong lúc chờ, hiển thị cả mg/L và mg/100ml. Trong README ghi rõ đây là thiết bị minh họa, không có giá trị pháp lý.

Cách tạo mẫu thử: bông tẩm cồn sát khuẩn hoặc chút rượu đặt cách cảm biến khoảng 5 cm. **Không thổi hơi ẩm hay nước bọt trực tiếp vào cảm biến.**

### 4.5 Ánh xạ thẻ → họ tên "từ file txt"

- `data/users.txt`: mỗi dòng `UID_HEX;Họ tên`. **Lưu file dạng UTF-8.**
- `tools/gen_users.py` sinh ra `Core/Src/app_users_db.c`, trong đó là mảng hằng lưu trong Flash. Chạy script mỗi khi sửa file txt (xem mục 7.5).
- Cách làm này đúng yêu cầu "ánh xạ cố định từ file txt", và khi bảo vệ dễ giải thích.

### 4.6 Lịch sử 3 lượt đo

- Buffer vòng 3 bản ghi: `{uid[4], tên, giờ, raw_mV, mgL_x1000, mức}`, lưu trong RAM.
- **Điểm cộng nếu dư thời gian:** lưu vào 56 byte NVRAM của DS1307. Nhờ có pin nuôi, lịch sử không mất khi rút điện.

---

## 5. Pipeline tổng thể và quy tắc "không mất code"

### 5.1 Pipeline (thứ tự công cụ)

```
 ┌──────────────────────┐   ┌──────────────────────┐   ┌──────────────────────┐
 │ ① TouchGFX Designer  │──►│ ② STM32CubeMX (.ioc) │──►│ ③ STM32CubeIDE       │
 │ - tạo dự án từ       │   │ - thêm SPI4, ADC1,   │   │ - import dự án       │
 │   template F429-DISCO│   │   USART1, GPIO       │   │ - viết code ở đúng   │
 │ - kéo thả giao diện  │   │ - FreeRTOS: task,    │   │   chỗ (mục 5.2)      │
 │ - Generate Code (F4) │   │   priority, queue    │   │ - Build → nạp →      │
 │                      │   │ - GENERATE CODE      │   │   debug, xem UART    │
 │                      │   │ - Lưu (Ctrl+S)       │   │                      │
 └──────────────────────┘   └──────────────────────┘   └──────────────────────┘
        ▲                          ▲                          │
        │  sửa giao diện            │ sửa chân / task          │
        └──────────────────────────┴──────────────────────────┘
          Mỗi lần quay lại ① hoặc ②: COMMIT trước → generate → kiểm tra diff → build
```

**Quy tắc vòng lặp:**
- **Sửa giao diện:** Designer → Generate Code → CubeIDE: chuột phải vào project → *Refresh* (F5) → Build.
- **Sửa chân, ngoại vi hoặc task:** CubeMX → Generate Code → Save → CubeIDE: Refresh → Build.
- **Nếu sau khi CubeMX generate mà build báo thiếu file hoặc lỗi trong thư mục TouchGFX:** mở lại Designer và bấm Generate Code một lần nữa để hai bên khớp nhau.

### 5.2 Generate lại sẽ ghi đè những gì? Code phải đặt ở đâu?

**Mỗi lần generate, hai công cụ sẽ ghi đè lại các file mà chúng sinh ra.** Code viết sai chỗ sẽ **mất mà không có cảnh báo**.

| Vị trí | Có bị ghi đè khi generate không? | Quy tắc |
|---|---|---|
| `TouchGFX/generated/**` (gồm các lớp `MainViewBase`, `HistoryViewBase`, font, ảnh) | **Có, xóa và sinh lại toàn bộ** | **Không bao giờ sửa** |
| `TouchGFX/gui/src/**`, `TouchGFX/gui/include/**` (`MainView.cpp`, `MainPresenter.cpp`, `Model.cpp`, …) | Không (chỉ tạo một lần khi thêm màn hình mới) | **Viết code giao diện ở đây** |
| `TouchGFX/assets/**`, file `*.touchgfx` | Do Designer quản lý | Chỉ người phụ trách giao diện sửa (mục 8) |
| `Core/Src/main.c`, `freertos.c`, `stm32f4xx_it.c`, … (do CubeMX sinh) | **Có, trừ phần giữa `/* USER CODE BEGIN … */` và `/* USER CODE END … */`** | Chỉ viết **bên trong** các khối USER CODE |
| `Core/Src/app_*.c`, `Core/Inc/app_*.h` (file nhóm tự tạo) | Không | **Đặt toàn bộ logic ở đây**. Đặt thẳng trong `Core/Src` và `Core/Inc` để khỏi phải sửa include path. |
| Hàm của task trong CubeMX | Chọn **"As external"** thì CubeMX không sinh hàm rỗng | Viết hàm task trong `app_tasks.c` |
| `STM32CubeIDE/.project`, `.cproject` | Có thể bị sửa | Không chỉnh tay trong *Project Properties* trừ khi bắt buộc |

> **Quy tắc vàng:** trước mỗi lần bấm Generate (dù ở Designer hay CubeMX), **commit trước**. Generate xong chạy `git status` và `git diff --stat` để xem file nào thay đổi. Nếu thấy code của mình bị xóa thì khôi phục từ commit vừa tạo (mục 8.5).

### 5.3 Hiểu đúng về pipeline và chuyện "generate bị reset"

| Cách hiểu ban đầu | Thực tế | Nhóm làm thế nào |
|---|---|---|
| "TouchGFX gen code cho IDE trước, sau đó mới đến CubeMX gen và lưu." | **Đúng với dự án tạo từ template bo mạch**, vì Designer tạo luôn cả file `.ioc`. Nhưng CubeMX khi generate cũng sinh lại một phần code TouchGFX (`TouchGFX/App`, `TouchGFX/target/generated`), nên đôi khi phải quay lại Designer generate thêm một lần. Nếu tự tạo dự án từ đầu (không dùng template), ST hướng dẫn ngược lại: CubeMX trước, Designer sau. | **Designer → CubeMX (Generate + Save) → Designer generate lại nếu build lỗi → CubeIDE Refresh + Build.** |
| "Mỗi lần sửa GUI trên TouchGFX thì nó reset hết." | **Chỉ đúng một phần.** Designer chỉ xóa và sinh lại `TouchGFX/generated/` (lớp `…ViewBase`, font, ảnh). Code trong `TouchGFX/gui/src/` (`MainView.cpp`, `Model.cpp`, …) **không bị đụng tới**. | Không bao giờ sửa trong `generated/`; viết code giao diện trong `gui/src`, `gui/include`. |
| (Chưa nhắc tới) | **CubeMX mới là chỗ dễ mất code nhất.** Khi generate, mọi code **ngoài** khối `USER CODE BEGIN/END` trong `main.c`, `freertos.c`, `stm32f4xx_it.c`, … đều bị xóa. Nếu từng tự thêm include path trong *Project Properties* thì cũng có thể bị mất. | Logic đặt trong `app_*.c`, `app_*.h`; trong file CubeMX sinh ra thì chỉ viết bên trong USER CODE; hàm task chọn **As external**; không sửa *Project Properties*. |
| "Đẩy lên Git với các nhánh khác nhau là an toàn." | **Đúng hướng nhưng chưa đủ.** Chia nhánh giúp làm song song, nhưng **không chống được việc generate ghi đè code**. Nếu 2 người cùng sửa `.touchgfx` hoặc `.ioc` trên 2 nhánh rồi merge, sẽ conflict hàng trăm dòng trong code sinh ra. Khi kéo code của bạn khác về, các file họ vừa generate cũng đè lên file ở máy mình, trông giống như bị "reset". | Mỗi người một nhánh **và** mỗi file sinh tự động chỉ có **một người sở hữu** (Nam: `.ioc`; Tài: `.touchgfx`); **commit trước khi generate**; conflict ở code sinh ra thì **generate lại**, không sửa tay (mục 8). |

**Bài thử bắt buộc ở ngày 1** (khoảng 10 phút, cả nhóm cùng xem, để ai cũng hiểu và trả lời được khi thầy hỏi):
1. Commit trạng thái hiện tại.
2. Trong `main.c`, thêm một dòng `printf("A");` **ngoài** khối USER CODE, và một dòng `printf("B");` **trong** khối `/* USER CODE BEGIN 2 */`.
3. Trong `MainView.cpp`, thêm một comment; trong `TouchGFX/generated/.../MainViewBase.cpp`, cũng thêm một comment.
4. Bấm Generate ở CubeMX, rồi Generate ở Designer. Chạy `git diff`.
5. Kết quả đúng: dòng `A` bị xóa; dòng `B` vẫn còn; comment trong `MainView.cpp` vẫn còn; comment trong `MainViewBase.cpp` bị xóa.
6. Khôi phục lại bằng `git checkout -- .`

---

## 6. Hướng dẫn chi tiết từng bước

### 6.1 Tạo dự án bằng TouchGFX Designer (chỉ 1 người làm, sau đó push lên Git)

1. Mở TouchGFX Designer → **Create**.
2. Mục *Select Board / Application Template*: chọn đúng **STM32F429I-DISCO Rev E** (kit của nhóm in nhãn **`MB1075E`** = Rev E; không chọn Rev D vì khác chip cảm ứng).
3. *Application Name*: `AlcoholMeter`. *Location*: thư mục repo, đường dẫn không dấu, không dấu cách.
4. Bấm **Create**. Designer tạo cây thư mục:
   ```
   AlcoholMeter/
   ├── AlcoholMeter.touchgfx         ← file giao diện (mở bằng Designer)
   ├── STM32F429I_DISCO_REV_xx.ioc   ← file cấu hình (mở bằng CubeMX)
   ├── Core/  Drivers/  Middlewares/ ← code do CubeMX sinh
   ├── TouchGFX/                     ← gui/ (code của mình), generated/ (không sửa), assets/
   ├── STM32CubeIDE/                 ← project để import vào CubeIDE
   └── gcc/ EWARM/ MDK-ARM/          ← project cho trình biên dịch khác (không dùng)
   ```
5. Bấm **Run Simulator** (F5) để kiểm tra Designer chạy được trên máy, rồi **Generate Code** (F4).
6. Commit `init: TouchGFX template F429 DISCO`, push lên `main`.

### 6.2 Thiết kế giao diện bằng kéo thả (người phụ trách giao diện)

#### 6.2.1 Bố cục chung

- Màn hình 240×320, chiều dọc (giữ nguyên như template).
- Tạo 2 màn hình trong cột bên trái (mục *Screens*): **Main** và **History**. Đổi tên `Screen1` thành `Main`; bấm **+** để thêm màn hình `History`.
- **Cách kéo thả:** chọn widget ở cột *Widgets* → kéo vào canvas → chỉnh X, Y, W, H, màu sắc ở bảng *Properties* bên phải. Đặt **Name** cho widget theo bảng dưới đây; code sẽ gọi widget bằng tên này.

#### 6.2.2 Màn hình Main

| Widget (loại) | Name | Nội dung / Wildcard | Ghi chú |
|---|---|---|---|
| Box | `bg` | Nền màu tối | Kéo phủ toàn màn hình |
| TextArea | `txtClock` | `<>`, buffer 24 | Giờ từ DS1307: `HH:MM:SS DD/MM/YYYY` |
| TextArea | `txtStatus` | `<>`, buffer 64 | "Quẹt thẻ nhân viên", "Bấm B1 để đo", "Hãy thổi… 3 s". **Tắt Auto-size, bật Wide Text Action = Word Wrap** |
| TextArea | `txtUid` | `UID: <>`, buffer 12 | |
| TextArea | `txtName` | `<>`, buffer 40 | Họ tên có dấu |
| TextArea | `txtRaw` | `Thô: <> V`, buffer 12 | |
| TextArea | `txtMgL` | `<> mg/L`, buffer 12 | Chữ to |
| TextArea | `txtBlood` | `<> mg/100ml`, buffer 12 | |
| TextArea | `txtLevel` | `<>`, buffer 32 | "KHÔNG PHÁT HIỆN", "MỨC 1 (≤ 0,25 mg/L)", … đổi màu theo mức |
| Box | `barBg` + `bar` | – | Thanh mức cồn thời gian thực: code đổi chiều rộng `bar` |
| Container *(thường, **không** dùng Custom Container)* | `popup` | Gồm Box và TextArea `txtPopup` (`<>`, buffer 100) | Mặc định **Visible = bỏ tick**. `txtPopup` **tắt Auto-size, H ≥ 70, bật Word Wrap** để không bị cắt chữ trên màn 240 px. |

#### 6.2.3 Màn hình History

| Widget | Name | Nội dung |
|---|---|---|
| TextArea × 3 | `txtH1`, `txtH2`, `txtH3` | `<>`, buffer 72. Mỗi dòng: `HH:MM DD/MM  Tên  0.123 mg/L  M1`. **Bắt buộc tắt Auto-size, W ≈ 224, H ≥ 44, bật Word Wrap** (chuỗi ~42 ký tự dài hơn chiều rộng 240 px). |
| TextArea | `txtHint` | Chữ cố định "Giữ B1 3 giây để quay lại" |

#### 6.2.4 Font tiếng Việt (bắt buộc, nếu không tên sẽ hiện ra ô vuông)

1. Vào **Texts** (thanh bên trái) → tab **Typographies**.
2. Tạo các typography, ví dụ `Default` (Verdana 16), `Large` (Verdana 28), `Small` (Verdana 12). Bpp = 4.
3. Với typography dùng cho chữ động (wildcard), cột **Wildcard Ranges** điền:
   `0x20-0x7E,0xC0-0x1B0,0x1EA0-0x1EF9,0x2013,0x2026,0x2264,0x2265`
   Dải này gồm ASCII, Latin mở rộng (Đ, đ, Ơ, ơ, Ư, ư), khối chữ tiếng Việt và 4 ký tự dùng trong chuỗi trạng thái/cảnh báo (`–`, `…`, `≤`, `≥`).
4. Chữ tĩnh gõ có dấu trong bảng Texts thì Designer tự đưa ký tự vào font, không cần làm thêm.
5. Mỗi TextArea chọn typography ở mục *Text → Typography*.

#### 6.2.5 Cách đặt wildcard cho TextArea

1. Chọn TextArea → *Properties → Text*: gõ nội dung có `<>`, ví dụ `UID: <>`.
2. Tick **Wildcard 1 → Use wildcard buffer**, đặt **Buffer size** theo bảng ở trên.
3. Khi generate, Designer tạo `txtUidBuffer[TXTUID_SIZE]` trong lớp `MainViewBase`. Code chỉ cần ghi chuỗi vào buffer này rồi gọi `txtUid.invalidate()` (xem mục 7.4).

#### 6.2.6 Interactions để chuyển màn hình từ code

TouchGFX chỉ sinh hàm chuyển màn hình (`gotoHistoryScreenNoTransition()`) nếu có một Interaction trỏ tới màn hình đó.

1. Màn **Main** → tab **Interactions** → **+ Add Interaction**:
   - Trigger: **Hardware button is clicked** → Button key: `1`
   - Action: **Change screen** → Screen: `History` → Transition: **No Transition**
2. Màn **History**: làm tương tự, trỏ về `Main`.
3. Ta không dùng bàn phím thật. Mục đích chỉ là để Designer sinh hàm `gotoHistoryScreenNoTransition()` và `gotoMainScreenNoTransition()`, rồi code gọi hai hàm này khi nhận `BTN_LONG`.

#### 6.2.7 Chạy thử và sinh code

- **Run Simulator (F5):** xem giao diện ngay trên PC, không cần kit. Người làm giao diện có thể làm song song từ ngày 1 mà không cần chờ phần cứng.
- **Generate Code (F4):** sinh code vào `TouchGFX/generated`, cập nhật project CubeIDE. Sau đó **commit riêng** với message `gen(ui): …`.
- **Không dùng "Run Target" (F6)** để nạp kit. Nạp bằng CubeIDE để dùng chung một cấu hình build với code của nhóm.

### 6.3 Cấu hình trong STM32CubeMX (người phụ trách tích hợp)

Mở `STM32F429I_DISCO_REV_xx.ioc` bằng **CubeMX**. Nếu CubeMX hỏi có muốn chuyển (migrate) sang phiên bản mới không: chỉ đồng ý khi cả nhóm đã thống nhất phiên bản.

> Template đã cấu hình sẵn LTDC, FMC/SDRAM, DMA2D, SPI5 (LCD), I2C3 (cảm ứng), FreeRTOS, TIM6 làm timebase. **Không tắt hoặc sửa các phần này.**

#### 6.3.1 Ngoại vi (tab *Pinout & Configuration*)

| Mục | Thiết lập |
|---|---|
| **Connectivity → SPI4** | Mode: **Full-Duplex Master**; Hardware NSS: Disable. Parameters: Data Size 8 bit, First Bit MSB, **Prescaler 32** (khoảng 2,8 MHz), CPOL **Low**, CPHA **1 Edge**. Kiểm tra chân đã nhận PE2, PE5, PE6. |
| **Analog → ADC1** | Tick **IN13** (PC3). **Clock Prescaler: PCLK2 divided by 8**, Resolution 12 bit, **Continuous Conversion: Enable**, **DMA Continuous Requests: Enable**, Sampling Time **480 cycles** (tín hiệu MQ3 chậm, lấy mẫu lâu sẽ ổn định hơn). Tab *DMA Settings* → Add → **ADC1**, Mode **Circular**, Data Width Half Word. |
| **Connectivity → USART1** | Mode **Asynchronous**, Baud **115200**, 8N1 (PA9/PA10) |
| **GPIO** | Bấm vào chân trên hình chip: **PE4** → GPIO_Output, label `RC522_CS`, Output level **High**. **PE3** → GPIO_Output, label `RC522_RST`, High. Kiểm tra **PA0** là GPIO_Input (label `B1`); PG13, PG14 là GPIO_Output (template thường đã có). |
| **I2C3** | Giữ nguyên (template đã có, dùng chung với DS1307) |

#### 6.3.2 NVIC (System Core → NVIC)

- Ngắt nào trong callback gọi hàm FreeRTOS (`...FromISR`, `osMessageQueuePut`) thì phải có **Preemption Priority ≥ 5** và tick cột **Uses FreeRTOS functions**. Trong thiết kế này, task chủ động đọc nút và dữ liệu, nên chỉ cần **giữ DMA2 Stream0 (ADC1) ở mức ≥ 5**.
- **Không đổi Timebase Source** (template dùng TIM6, vì SysTick dành cho FreeRTOS).

#### 6.3.3 Clock

Giữ **180 MHz** như template. Không sửa tab *Clock Configuration*.

#### 6.3.4 FreeRTOS: task, độ ưu tiên, queue, mutex

Vào **Middleware and Software Packs → FREERTOS** (Interface **CMSIS_V2**).

**Tab Tasks and Queues → Tasks → Add.** Với mỗi task điền theo bảng ở mục 4.2:

| Trường | Ví dụ cho SensorTask |
|---|---|
| Task Name | `SensorTask` |
| Priority | `osPriorityAboveNormal` |
| Stack Size (Words) | `512` |
| Entry Function | `StartSensorTask` |
| Code Generation Option | **As external** (CubeMX không sinh hàm rỗng; ta tự viết trong `app_tasks.c`) |
| Allocation | Dynamic |

Thêm lần lượt `ButtonTask` (AboveNormal, 256), `AppTask` (Normal, 512), `RfidTask` (BelowNormal, 512). Sửa `defaultTask` thành **osPriorityLow**. **Không sửa `GUI_Task`.**

**Tab Tasks and Queues → Queues → Add:**
- `appEventQueue`: Queue Size `8`, Item Size `AppEvent_t`
- `uiQueue`: Queue Size `4`, Item Size `UiMsg_t`

CubeMX sẽ sinh `sizeof(AppEvent_t)`, nên các kiểu này phải được include trong `main.h`, ở khối `/* USER CODE BEGIN Includes */`: thêm `#include "app_types.h"`.

**Tab Mutexes → Add:** `sensorMutex`.

**Tab Config parameters:**
- `TOTAL_HEAP_SIZE`: tăng (ví dụ lên 65536). Xem tab *FreeRTOS Heap Usage* để chắc chắn đủ.
- `USE_MUTEXES`: Enabled.
- `CHECK_FOR_STACK_OVERFLOW`: **Option2**, để phát hiện task bị tràn stack.

#### 6.3.5 Project Manager và sinh code

- *Project → Toolchain/IDE*: **STM32CubeIDE**. Giữ nguyên tên và đường dẫn của template.
- *Code Generator*: giữ tick **Keep User Code when re-generating**.
- Bấm **GENERATE CODE** → **Ctrl+S** để lưu file `.ioc`.
- Chạy `git status` để kiểm tra, rồi commit riêng: `gen(ioc): add SPI4 ADC1 USART1 + tasks`.

### 6.4 Import, build, nạp và debug trong STM32CubeIDE

1. *File → Import → General → Existing Projects into Workspace* → Browse tới thư mục **`AlcoholMeter/STM32CubeIDE`** → Finish.
   **Không tick "Copy projects into workspace"**, nếu không IDE sẽ làm việc trên bản sao ngoài repo.
2. Build: *Project → Build Project* (Ctrl+B). Lần đầu build mất vài phút vì phải biên dịch TouchGFX.
3. Cắm kit qua cổng USB ST-LINK (cổng mini-USB). Chọn *Run → Debug As → STM32 C/C++ Application* → OK (dùng ST-LINK GDB server) để nạp và chạy debug. Muốn chạy không debug thì chọn *Run As*.
4. Mở Tera Term, chọn cổng **STLink Virtual COM Port**, 115200 để xem log (hàm `App_Log` trong `app_tasks.c`).
5. Mỗi lần Designer hoặc CubeMX vừa generate xong: chuột phải vào project → **Refresh**, rồi Build lại.

### 6.5 Cấu trúc file code của nhóm

```
firmware/Core/Inc, firmware/Core/Src   app_*.h / app_*.c      → chép vào AlcoholMeter/Core/Inc, Core/Src
firmware/TouchGFX/gui                  Model, Main*, History*  → chép vào AlcoholMeter/TouchGFX/gui
data/users.txt  ·  tools/  ·  tests/  ·  docs/
AlcoholMeter/                          dự án do TouchGFX Designer + CubeMX tạo (mục 6.1)
```

Driver RC522 được nhóm tự viết (`app_rfid.c`) trên HAL SPI, không cần thư viện `tm_stm32f4_mfrc522` của slide. Thư viện đó viết cho Standard Peripheral Library cũ, phải sửa nhiều mới chạy với HAL. Khi bảo vệ, nên giải thích được trình tự REQA → Anticollision → BCC → HALT trong file này.

---

## 7. Code đã viết sẵn (thư mục `firmware/`)

Code ứng dụng **đã được viết, kiểm thử logic trên PC và biên dịch thử cho Cortex-M4**. Không cần chép code mẫu từ tài liệu này nữa.

| File | Nội dung | Người phụ trách đọc hiểu / chỉnh |
|---|---|---|
| `firmware/Core/Inc/app_config.h` | **Mọi tham số cần chỉnh**: RL, hệ số A/B, ngưỡng, thời gian, đặt giờ RTC | Cả nhóm |
| `app_types.h` | `AppEvent_t`, `UiMsg_t`, `Record_t`, `DateTime_t` | Nam |
| `app_tasks.c/.h` | 4 task, log UART, LED, `App_EarlyInit`, `App_RtosInit` | Nam |
| `app_fsm.c/.h` | Máy trạng thái (thuần logic, có kiểm thử) | Nam |
| `app_history.c/.h` | Lịch sử 3 lượt (buffer vòng) | Nam |
| `app_mq3.c/.h` | ADC → V → Rs → mg/L → mg/100ml → mức | Vũ Minh |
| `app_rfid.c/.h` | Driver MFRC522 qua SPI4 bằng HAL (REQA → Anticollision → BCC → HALT) | Ngô Minh |
| `app_ds1307.c/.h`, `app_datetime.c/.h` | DS1307 qua I2C3, BCD, đặt giờ theo giờ biên dịch | Ngô Minh |
| `app_users.c`, `app_users_db.h`, `app_users_db.c` (tự sinh) | Tra họ tên theo UID | Ngô Minh |
| `app_fmt.c/.h` | In số thực không cần `printf("%f")`, cắt UTF-8 an toàn | – |
| `firmware/TouchGFX/gui/**` | `Model` (đọc queue, RTC; dữ liệu giả khi chạy Simulator), `Main*`, `History*` | Tài |
| `tools/gen_users.py` | `data/users.txt` → `app_users_db.c` | Ngô Minh |
| `tools/copy_to_project.ps1` | Chép `firmware/` vào dự án thật | Nam |
| `docs/TICH_HOP_MAIN.md` | **Checklist CubeMX + các dòng cần thêm vào `main.c`/`main.h`** + bảng lỗi hay gặp | Nam |
| `tests/host/run.sh` | Kiểm thử logic trên PC: `bash tests/host/run.sh` | Cả nhóm |
| `tests/arm_check/run.sh`, `run_gui.sh` | Biên dịch thử bằng arm-none-eabi-gcc của CubeIDE | Nam |

**Quy trình đưa code vào dự án** (sau bước 6.1–6.3):

```powershell
powershell -ExecutionPolicy Bypass -File tools\copy_to_project.ps1 -Project AlcoholMeter
```

Sau đó làm theo `docs/TICH_HOP_MAIN.md`: thêm 3 dòng vào `main.h`/`main.c`, rồi Refresh và Build.

**Sửa code thì sửa ở `firmware/`** (nơi có kiểm thử), rồi chạy lại script chép. Hoặc sửa trực tiếp trong dự án rồi chép ngược lại; nhóm thống nhất một cách và giữ cách đó.

---

## 8. Git: nhánh, người sở hữu file, xử lý khi generate làm mất code

### 8.1 Vì sao phải cẩn thận

- **Mỗi lần Designer generate, toàn bộ `TouchGFX/generated/` bị xóa và sinh lại.** Mỗi lần CubeMX generate, mọi code nằm ngoài khối USER CODE bị xóa. Code viết sai chỗ sẽ mất.
- **File `.touchgfx`, `.ioc` và code sinh ra rất khó merge bằng tay.** Nếu 2 người cùng sửa giao diện trên 2 nhánh, khi merge sẽ conflict hàng trăm dòng.

### 8.2 Nhánh

| Nhánh | Người làm | Nội dung |
|---|---|---|
| `main` | Cả nhóm (chỉ merge qua Pull Request) | **Luôn build được và chạy được** |
| `feature/ioc-rtos` | Nam | File `.ioc`, task, queue, `app_tasks.c`, `app_fsm.c` |
| `feature/mq3` | Vũ Minh | `app_mq3.c`, hiệu chuẩn |
| `feature/rfid-rtc` | Ngô Minh | `app_rfid.c`, `app_ds1307.c`, `users.txt`, script |
| `feature/ui` | Tài | File `.touchgfx`, `TouchGFX/gui/**`, assets |

### 8.3 Mỗi file chỉ có một người sở hữu

- **Chỉ Nam được mở `.ioc` và bấm Generate trong CubeMX.** Ai cần thêm chân, ngoại vi hay task thì nhắn Nam.
- **Chỉ Tài được mở `.touchgfx` và bấm Generate trong Designer.** Ai cần thêm widget thì nhắn Tài.
- Những người còn lại chỉ sửa file `app_*.c/.h` của mình.
- Trong ngày 1–2, Vũ Minh và Ngô Minh có thể test driver trên **dự án CubeMX nháp riêng** (không có TouchGFX, chỉ in ra UART). Code driver đã viết thành file `app_*.c` thì chỉ việc copy sang dự án chính.

### 8.4 Quy trình hằng ngày

```bash
# Sáng: lấy code mới nhất từ main về nhánh của mình
git checkout feature/mq3
git fetch origin
git merge origin/main

# Trước khi generate (chỉ người sở hữu .ioc hoặc .touchgfx)
git add -A && git commit -m "checkpoint: trước khi generate"
#   → generate trong Designer hoặc CubeMX
git status && git diff --stat            # xem file nào bị đổi
#   → build thử trong CubeIDE
git add -A && git commit -m "gen(ui): thêm màn History"   # commit code sinh ra riêng

# Tối: đẩy lên và mở Pull Request vào main, nhờ 1 người review
git push origin feature/mq3
```

- Đặt tên commit theo loại: `feat(mq3): …`, `fix(rfid): …`, `gen(ioc): …`, `gen(ui): …`, `docs: …`.
- **Merge vào `main` ít nhất mỗi ngày một lần**, không để dồn đến cuối.

### 8.5 Khi generate xong mà bị mất code hoặc bị conflict

- **Mất code sau khi generate:** xem file nào bị đổi bằng `git diff`. Khôi phục file từ commit checkpoint bằng `git checkout HEAD -- <file>`, hoặc chép lại đoạn code bị mất vào trong khối USER CODE, rồi generate lại.
- **Conflict trong code sinh ra** (`TouchGFX/generated/**`, `.ioc`, `.touchgfx`, `.cproject`, phần ngoài USER CODE): **không sửa tay**. Lấy bản của người sở hữu file (`git checkout --theirs <file>` hoặc `--ours`), sau đó người sở hữu mở công cụ và **Generate lại**.
- Sửa giao diện hoặc `.ioc` xong thì merge vào `main` sớm, để người khác lấy về trước khi kịp phát sinh conflict.

### 8.6 `.gitignore` gợi ý

```
# Build output
**/Debug/
**/Release/
TouchGFX/build/
TouchGFX/simulator/msvs/**/Debug/
TouchGFX/simulator/msvs/**/Release/
*.o
*.d
*.su
*.map
# IDE / máy cá nhân
.metadata/
.settings/
*.launch
.vs/
```

**Vẫn commit** `TouchGFX/generated/` và code CubeMX sinh ra. Như vậy ai clone về cũng build được ngay mà không cần tự generate.

---

## 9. Phân công

| Thành viên | MSSV | Làm chính | Review chéo |
|---|---|---|---|
| **Trần Hoài Nam** | 20230054 | **Sở hữu `.ioc`**: cấu hình CubeMX, FreeRTOS (task, độ ưu tiên, queue, mutex), `app_tasks.c`, `app_fsm.c` (máy trạng thái, lịch sử), ButtonTask, tích hợp phần mềm | ADC / MQ3 |
| **Vũ Tuấn Minh** | 20230053 | Phần mềm đo MQ3: ADC1 + DMA, lọc trung bình, R0, công thức và bảng quy đổi, ngưỡng thấp, LED; DS1307 qua I2C3 (đặt giờ, đọc giờ, BCD) | Màn hình TouchGFX |
| **Ngô Vũ Minh** | 20230084 | **Sở hữu `.touchgfx`**: 2 màn hình, font tiếng Việt, Model/Presenter/View; RC522 qua SPI4, `users.txt` + script sinh mã | FreeRTOS |
| **Đỗ Văn Tài** | 20230062 | Phần cứng: sơ đồ nối dây, lắp mạch 3 module với kit, mạch chia áp, nguồn cấp; nạp và kiểm thử trên mạch thật; quản lý GitHub, ảnh, video | RC522 + RTC |

> Bảng này đã cập nhật ngày 26/12/2026. Bảng tiến độ ở mục 10 ghi theo cách chia ban đầu.

---

## 10. Tiến độ 7 ngày

> Ngày 7 phải xong **trước ngày bảo vệ ít nhất 1 ngày**, nên muộn nhất là **20–21/12** phải bắt đầu ngày 1. Chỉ làm phần bắt buộc ở mục 1; các điểm cộng chỉ làm nếu ngày 6 còn dư thời gian.

| Ngày | Nam (tích hợp) | Vũ Minh (MQ3) | Ngô Minh (RC522 + RTC) | Tài (giao diện + nút) | Kết quả cuối ngày |
|---|---|---|---|---|---|
| **0** (làm trước) | Tạo repo, điền sheet, đăng ký giờ; **tạo dự án từ template (6.1)** và push | **Cắm điện cho MQ3 chạy 24 h**; cài công cụ | Cài công cụ | Cài công cụ | Cả 4 người build và nạp được template |
| **1** | Cả nhóm làm **bài thử "generate có xóa gì"** (mục 5.3); sau đó CubeMX: SPI4, ADC1, USART1, GPIO, các task và queue (6.3) → push | Dự án nháp: mạch chia áp, đọc ADC bằng polling, in ra UART | Dự án nháp: RC522 qua SPI4, in UID ra UART | Kéo thả 2 màn hình, font tiếng Việt, wildcard, interactions (6.2); chạy thử bằng simulator | Dự án chính đã có đủ ngoại vi và task |
| **2** | `app_types.h`, `app_tasks.c` khung, `app_fsm.c` rỗng; nạp thử: các task chạy, không treo | ADC + DMA, lọc trung bình; đo RL, R0 | DS1307 (BCD); `users.txt` + script | ButtonTask; Model/Presenter/View nhận dữ liệu từ `uiQueue` | **Mốc 1:** mọi driver chạy được |
| **3** | Gộp các driver vào dự án chính | Đưa `app_mq3.c` vào dự án chính; công thức mg/L | Đưa RFID và RTC vào dự án chính; RTC đọc trong `Model::tick` | Màn hình hiện dữ liệu thật | Màn hình hiện giá trị thật |
| **4** | Máy trạng thái đầy đủ, popup cảnh báo, lịch sử | Lấy đỉnh khi đo, ngưỡng thấp, LED | Xử lý thẻ lạ, quẹt lặp lại | Màn History, chuyển màn khi giữ B1 | **Mốc 2:** chạy trọn một lượt đo |
| **5** | Sửa lỗi, chỉnh stack và độ ưu tiên | Hiệu chuẩn bằng bông tẩm cồn, lập bảng quy đổi | Kiểm thử RFID và RTC | Làm đẹp giao diện; **quay video dự phòng** | Đạt đủ 5 yêu cầu |
| **6** | README mục 5–6 | README phần MQ3, bảng hiệu chuẩn | README sơ đồ nối dây, bảng linh kiện | README mục 1, 2, 7; ảnh, video | README hoàn chỉnh |
| **7** | Tổng duyệt, hỏi đáp chéo (mục 13) | Tổng duyệt | Tổng duyệt | Tổng duyệt | Sẵn sàng bảo vệ |

**Đường găng:** ngày 0–1 phải có dự án gốc và `.ioc` hoàn chỉnh. Nếu bị kẹt ở bước này, cả nhóm dồn vào giúp trước. Họp nhanh 10 phút cuối mỗi ngày. Hết ngày 4 mà chưa chạy trọn một lượt đo thì bỏ WARMUP và phần làm đẹp.

---

## 11. Khung README.md nộp cho thầy

Theo mẫu `README.HENHUNG.md`:

1. **GIỚI THIỆU**: chép nguyên đề bài; hướng tiếp cận; danh sách tính năng; ảnh sản phẩm.
2. **TÁC GIẢ**: nhóm pikachu; bảng gồm STT, Họ tên, MSSV, **Công việc** (lấy từ mục 9).
3. **MÔI TRƯỜNG HOẠT ĐỘNG**: STM32F429I-DISC1; phiên bản các công cụ (mục 2); bảng linh kiện gồm STT, Tên linh kiện, Ý nghĩa.
4. **SƠ ĐỒ SCHEMATIC**: bảng nối chân (mục 3.1) kèm ảnh mạch thật hoặc hình vẽ.
5. **TÍCH HỢP HỆ THỐNG**: sơ đồ khối; bảng task và độ ưu tiên; queue; máy trạng thái (mục 4).
6. **ĐẶC TẢ HÀM**: chú thích Doxygen cho `MQ3_ReadVoltage`, `MQ3_ToMgL`, `RFID_ReadUID`, `Users_Lookup`, `DS1307_GetTime`, `History_Push`, `StartButtonTask`, …
7. **KẾT QUẢ**: ảnh từng màn hình kèm chú thích; video demo; bảng hiệu chuẩn; hạn chế và hướng phát triển.

---

## 12. Rủi ro

| Rủi ro | Cách xử lý |
|---|---|
| Lệch phiên bản công cụ giữa các thành viên | Cài cùng phiên bản từ ngày 0; chỉ người sở hữu mới mở `.ioc` và `.touchgfx` |
| Generate làm mất code | Code chỉ đặt trong `app_*.c`, khối USER CODE, `TouchGFX/gui/`; luôn commit trước khi generate |
| MQ3 trôi, chậm về ngưỡng | Burn-in 24 h; WARMUP 60 s; ngưỡng tương đối; khi demo bật máy sớm 5 phút |
| Cháy ADC hoặc RC522 | Mạch chia áp; RC522 chỉ cấp 3V; đo bằng đồng hồ trước khi cắm |
| Tranh chấp bus I2C3 | Chỉ đọc RTC trong GUI_Task |
| Treo hoặc tràn stack | `CHECK_FOR_STACK_OVERFLOW` Option2; mọi task đều có lệnh chờ; không gọi hàm chặn trong `Model::tick` |
| Tên hiện thành ô vuông | Cấu hình Wildcard Ranges tiếng Việt từ ngày 1 |
| Hỏng linh kiện sát ngày bảo vệ | Quay video dự phòng từ ngày 5; giữ log UART làm bằng chứng |

---

## 13. Câu hỏi ôn khi bảo vệ

- **SPI:** 4 dây và vai trò; CPOL/CPHA; vì sao chân CS điều khiển bằng GPIO; RC522 đọc UID theo trình tự nào (REQA → Anticollision).
- **I2C:** START/STOP, ACK, địa chỉ 7 bit; DS1307 là 0x68, STMPE811 là 0x41; vì sao cần điện trở kéo lên; định dạng BCD.
- **ADC:** độ phân giải 12 bit; `V = X × 3,0 / 4095`; polling, ngắt và DMA khác nhau thế nào; vì sao cần chia áp; vì sao chọn sampling time dài.
- **MQ3:** nguyên lý cảm biến SnO2, Rs/R0, vì sao phải nung nóng, ảnh hưởng của độ ẩm.
- **FreeRTOS:** task, độ ưu tiên, lập lịch preemptive, vì sao task nào cũng phải có lệnh chờ; queue và mutex; chọn độ ưu tiên dựa vào đâu; ngắt gọi hàm FreeRTOS phải có priority ≥ 5.
- **TouchGFX:** mô hình Model–View–Presenter; `handleTickEvent` / `Model::tick`; wildcard buffer và `invalidate()`; vì sao không sửa thư mục `generated/`; quy trình Designer → CubeMX → CubeIDE.
- **Nút bấm:** chống dội phím, phát hiện giữ 3 s.
- **Tổng thể:** vẽ được luồng từ lúc quẹt thẻ đến khi hiện kết quả; tại sao dùng SPI4 mà không dùng SPI5.

---

## 14. Tài liệu tham khảo

- Slide môn học: chương 3 (GPIO, CubeMX), chương 4 (SPI/RC522, I2C, UART), chương 5 (ADC, ngắt, DMA), chương 6 (FreeRTOS, TouchGFX); `stm32f429zi.pdf`; `mb1075-f429i-e01_schematic.pdf`.
- Mẫu README: https://github.com/neittien0110/ProjectSample/blob/master/README.HENHUNG.md
- Các repo của thầy: https://github.com/neittien0110
- Tài liệu TouchGFX: https://support.touchgfx.com (các mục Designer, Wildcards, Backend Communication)
- Nhóm khóa trước làm cùng đề (chỉ tham khảo, **không sao chép**): https://github.com/lqdung24/henhung_loops
- Datasheet MQ-3 (Hanwei), DS1307 (Maxim), MFRC522 (NXP).
