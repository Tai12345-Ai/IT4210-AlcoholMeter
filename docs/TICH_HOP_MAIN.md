# Tích hợp code nhóm vào dự án CubeMX + TouchGFX

Làm theo thứ tự sau, **sau khi** đã:
1. tạo dự án bằng TouchGFX Designer (KE_HOACH_BTL.md mục 6.1),
2. cấu hình CubeMX theo mục 6.3 và bấm Generate,
3. chạy `tools\copy_to_project.ps1`.

Mọi thứ dưới đây chỉ viết **bên trong** các khối `USER CODE BEGIN … END`, để CubeMX generate lại cũng không bị xóa.

---

## 1. Checklist trong CubeMX (nếu thiếu thì build lỗi hoặc chạy sai)

| Mục | Giá trị bắt buộc | Code nào dùng |
|---|---|---|
| ADC1 | IN13 (PC3), Prescaler PCLK2/8, Continuous Enable, DMA Continuous Requests Enable, DMA **Circular**, Half Word, Sampling 480 cycles | `hadc1` |
| SPI4 | Full-Duplex Master, 8 bit, MSB, CPOL Low, CPHA 1 Edge, Prescaler 32 | `hspi4` |
| PE4 | GPIO_Output, **User Label = `RC522_CS`**, mức ban đầu High | `RC522_CS_Pin`, `RC522_CS_GPIO_Port` |
| PE3 | GPIO_Output, **User Label = `RC522_RST`**, mức ban đầu High | `RC522_RST_Pin`, `RC522_RST_GPIO_Port` |
| I2C3 | Có sẵn trong template. Nếu chưa có: I2C, PA8 = SCL, PC9 = SDA, 100 kHz | `hi2c3` |
| USART1 | Asynchronous, 115200 8N1 (PA9/PA10) | `huart1` |
| PA0 | GPIO_Input (nút B1) | ButtonTask |
| PG13, PG14 | GPIO_Output | LED |
| FreeRTOS → Tasks | `SensorTask`/`StartSensorTask` AboveNormal 512 · `ButtonTask`/`StartButtonTask` AboveNormal 256 · `AppTask`/`StartAppTask` Normal 512 · `RfidTask`/`StartRfidTask` BelowNormal 512. **Code Generation Option = As external** cho cả 4. `defaultTask` → Low. **Không sửa GUI_Task.** | `app_tasks.c` |
| FreeRTOS → Queues | `appEventQueue`: size 8, item `AppEvent_t` · `uiQueue`: size 4, item `UiMsg_t` | `appEventQueueHandle`, `uiQueueHandle` |
| FreeRTOS → Mutexes | `sensorMutex` | `sensorMutexHandle` |
| FreeRTOS → Config | `TOTAL_HEAP_SIZE` ≥ 64 KB (xem tab Heap Usage), `USE_MUTEXES` Enabled, `CHECK_FOR_STACK_OVERFLOW` Option2, `TICK_RATE_HZ` 1000 | |

Tên User Label và tên queue/mutex phải **đúng từng chữ**. Code tham chiếu đúng các tên này.

---

## 2. `Core/Inc/main.h`

```c
/* USER CODE BEGIN Includes */
#include "app_types.h"      /* để CubeMX dùng được sizeof(AppEvent_t), sizeof(UiMsg_t) cho queue */
/* USER CODE END Includes */
```

## 3. `Core/Src/main.c`

```c
/* USER CODE BEGIN Includes */
#include "app_tasks.h"
/* USER CODE END Includes */
```

```c
  /* USER CODE BEGIN 2 */
  App_EarlyInit();          /* RC522, DS1307, ADC + DMA – trước khi bật scheduler */
  /* USER CODE END 2 */
```

```c
  /* USER CODE BEGIN RTOS_MUTEX */
  App_RtosInit();           /* mutex cho log UART */
  /* USER CODE END RTOS_MUTEX */
```

> Nếu CubeMX đặt phần khởi tạo FreeRTOS trong `freertos.c` / `app_freertos.c` thay vì `main.c`, thì `App_RtosInit()` đặt vào khối `USER CODE BEGIN RTOS_MUTEX` của file đó.

---

## 4. Build và nạp

1. CubeIDE → chuột phải project → **Refresh** → **Build** (Ctrl+B).
2. Mở Tera Term, chọn **STLink Virtual COM Port**, 115200. Nạp (Run/Debug) và xem log:
   ```
   === May thoi nong do con - nhom pikachu ===
   [RFID] VersionReg=0x92 (OK)
   [RTC] 08:30:00 28/12/2026
   [MQ3] t=1000 state=WARMUP V=0.412
   ```
3. **Lấy UID thẻ:** quẹt từng thẻ, log in ra `[RFID] UID=A3F21C09`. Chép các UID này vào `data/users.txt`, rồi chạy lại `python tools/gen_users.py --out AlcoholMeter/Core/Src/app_users_db.c` và build lại.
4. **Đặt giờ DS1307 lần đầu:** trong `app_config.h`, bỏ comment dòng `#define APP_RTC_SET_FROM_BUILD_TIME`, rồi build và nạp **một lần**. Sau đó comment lại, build và nạp lần nữa.
5. **Debug nhanh, không muốn chờ làm nóng 60 s:** tạm đặt `WARMUP_MS` trong `app_config.h` thành `3000u`. **Nhớ trả lại 60000u trước khi demo.**

---

## 5. Lỗi hay gặp

| Triệu chứng | Nguyên nhân / cách sửa |
|---|---|
| `undefined reference to StartSensorTask` | Chưa chép `app_tasks.c` vào `Core/Src`, hoặc chưa Refresh project |
| `RC522_CS_Pin undeclared` | Chưa đặt User Label cho PE4/PE3 đúng tên |
| `'AppEvent_t' undeclared` trong main.c | Thiếu `#include "app_types.h"` trong `main.h` |
| `gotoHistoryScreenNoTransition` không tồn tại | Chưa tạo Interaction "Change screen → History" trong Designer (mục 6.2.6), hoặc chưa Generate |
| `txtStatusBuffer` không tồn tại | Widget chưa đặt đúng tên hoặc chưa tick Wildcard → Use wildcard buffer |
| `[RFID] VersionReg=0x00` hoặc `0xFF` | Dây SPI sai, RC522 chưa cấp 3V, hoặc chân CS không phải PE4 |
| `[RTC] KHONG thay DS1307` | Chưa cấp 5V, SDA/SCL bị đảo, hoặc module có điện trở kéo lên 5V (xem mục 3.2) |
| Tên hiện thành ô vuông | Typography thiếu Wildcard Ranges tiếng Việt (mục 6.2.4) |
| Kit treo sau vài giây | Tràn stack hoặc heap: tăng `TOTAL_HEAP_SIZE`, xem `vApplicationStackOverflowHook` |
