# Hướng dẫn mắc mạch thực tế & Kiểm thử phần cứng – BTL CO3009

Tài liệu này hướng dẫn chi tiết cách chuẩn bị linh kiện, cắm mạch thực tế trên kit **XNUCLEO-F103RB**, kiểm thử phần cứng từng bước và xử lý sự cố thường gặp cho bài tập lớn **Hệ thống đèn giao thông thông minh (CO3009)**.

---

## 1. Danh sách linh kiện cần chuẩn bị

| STT | Tên linh kiện | Số lượng | Ghi chú |
|---:|---|---:|---|
| 1 | Board **XNUCLEO-F103RB (LOTUS VN)** | 1 | Vi điều khiển `STM32F103RBT6` (LQFP64), có 2 cổng Micro-USB (`STLink` bên phải và `USB` ở giữa) |
| 2 | **Grove Base Shield màu đen** (chuẩn Arduino Uno) | 1 | 4 khe trắng Digital (`D3-D4`, `D5-D6`, `D7-D8`, `D9-D10`), 4 khe **đỏ I2C**, 4 khe vàng `A0–A3` (không dùng) |
| 3 | Module **đèn giao thông `ACLAB_HCMUT`** (2 tín hiệu) | 2 | Lắp cho Tuyến 1 (`TL1`) và Tuyến 2 (`TL2`); in sẵn bảng mã `00-OFF`, `01-YEL`, `10-GRE`, `11-RED` |
| 4 | Module **nút nhấn 2 nút** (`Fn` / `Ctrl`) | 2 | Sử dụng đủ 4 nút (`BTN_0` .. `BTN_3`); chân `SW1 \| SW2 \| Vcc \| GND` |
| 5 | Cảm biến nhiệt độ – độ ẩm **DHT20** (giao tiếp I2C) | 1 | Địa chỉ I2C 7-bit cố định: `0x38` |
| 6 | Màn hình **OhStem I2C LCD** (`www.ohstem.vn`) | 1 | Địa chỉ I2C 7-bit in sẵn trên mạch: **`0x21`** (HAL dùng `0x42`) |
| 7 | Dây cáp **Grove 4 pin** (chuẩn JST-PH 2.0mm) | 6 | 2 dây cho đèn, 2 dây cho nút nhấn, 2 dây cho I2C |
| 8 | Cáp **Micro-USB** có truyền dữ liệu | 1 | Cắm vào cổng **`STLink`** (bên phải cạnh trên board, cạnh chữ `LOTUS VN`) |

> **Lưu ý:** Nếu không có Grove Base Shield, bạn vẫn có thể mắc bằng breadboard và dây cắm đực–cái (Dupont). Xem hướng dẫn chi tiết ở mục **3.6**.

---

## 2. Bảng ánh xạ chân Arduino ↔ STM32F103RB

Bảng dưới đây đã được đối chiếu chính xác với **schematic Figure 2** và file cấu hình [`traffic_light/traffic_light.ioc`](traffic_light/traffic_light.ioc) (có thể dùng trực tiếp cho **mục 3.1** trong báo cáo).

| Chân Arduino / Khe | Chân STM32F103RB | Chế độ cấu hình (GPIO / Ngoại vi) | Nhãn trong code | Chức năng trong hệ thống |
|---|---|---|---|---|
| **D3** | **PB3** | `GPIO_Output` (Push-Pull) | `TL1_A` | Bit A điều khiển Đèn giao thông 1 (Tuyến 1) |
| **D4** | **PB5** | `GPIO_Output` (Push-Pull) | `TL1_B` | Bit B điều khiển Đèn giao thông 1 (Tuyến 1) |
| **D5** | **PB4** | `GPIO_Output` (Push-Pull) | `TL2_A` | Bit A điều khiển Đèn giao thông 2 (Tuyến 2) |
| **D6** | **PB10** | `GPIO_Output` (Push-Pull) | `TL2_B` | Bit B điều khiển Đèn giao thông 2 (Tuyến 2) |
| **D7** | **PA8** | `GPIO_Input` (Internal Pull-Up) | `BTN_0` (`BTN_MODE`) | Chuyển chế độ: `Mode 1 → 2 → 3 → 4 → 1` |
| **D8** | **PA9** | `GPIO_Input` (Internal Pull-Up) | `BTN_1` (`BTN_DEC_TOGGLE`) | Mode 1: `Auto ↔ Manual` · Mode 2/3/4: **Giảm `-1s`** (giữ lâu lặp) |
| **D9** | **PC7** | `GPIO_Input` (Internal Pull-Up) | `BTN_2` (`BTN_INC_NEXT`) | Manual: đổi pha kế · Mode 2/3/4: **Tăng `+1s`** (giữ lâu lặp) |
| **D10** | **PB6** | `GPIO_Input` (Internal Pull-Up) | `BTN_3` (`BTN_SAVE`) | Mode 2/3/4: **Lưu (`Save`)** giá trị thời gian |
| **D15 (I2C)** | **PB8** | `I2C1_SCL` (100 kHz, remapped) | `I2C1_SCL` | Đường xung clock I2C dùng chung (DHT20 + LCD1602) |
| **D14 (I2C)** | **PB9** | `I2C1_SDA` (100 kHz, remapped) | `I2C1_SDA` | Đường dữ liệu I2C dùng chung (DHT20 + LCD1602) |
| *On-board* | **PA5** | `GPIO_Output` (Push-Pull) | `LD2` | LED xanh lá trên board (heartbeat mỗi `500 ms`) |
| *On-board* | **PC9** | `GPIO_Output` (Push-Pull) | `PC9` | LED phụ trên board (demo one-shot task sau `2 s`) |
| *On-board* | **PC13** | `GPIO_EXTI13` (Internal Pull-Up) | `B1` | Nút nhấn USER màu xanh trên board (chưa dùng trong FSM) |

> **Thông số hệ thống kèm theo (từ `traffic_light.ioc`):**
> - Vi điều khiển: `STM32F103RBTx`
> - Clock TIM2: `f_TIM = 8 MHz`, `Prescaler = 7999`, `Period (ARR) = 9` → **Ngắt tick = `10 ms`**.
> - Debug: `PA13 = SWDIO`, `PA14 = SWCLK` (**Serial Wire**).
> - UART2 (dự phòng debug): `PA2 = TX`, `PA3 = RX`.

---

## 3. Hướng dẫn cắm mạch từng bước

### Sơ đồ kết nối tổng quan (ASCII)

```text
                       +-----------------------------------+
                       |      MAY TINH (STM32CubeIDE)      |
                       +-----------------+-----------------+
                                         | Cap Micro/Mini-USB
                                         v
         +---------------------------------------------------------------+
         |            XNUCLEO-F103RB  +  Grove Base Shield               |
         |                                                               |
         |  [Khe D3-D4]    [Khe D5-D6]    [Khe D7-D8]    [Khe D9-D10]    |
         |  PB3, PB5       PB4, PB10      PA8, PA9       PC7, PB6        |
         +------+--------------+--------------+--------------+-----------+
                |              |              |              |
                v              v              v              v
          +-----------+  +-----------+  +-----------+  +-----------+
          | DEN GT 1  |  | DEN GT 2  |  | NUT NHAN  |  | NUT NHAN  |
          |  (TL1)    |  |  (TL2)    |  |  1 (0, 1) |  |  2 (2, 3) |
          +-----------+  +-----------+  +-----------+  +-----------+

         +---------------------------------------------------------------+
         |  [Khe I2C DO #1]                     [Khe I2C DO #2]          |
         |  PB8(SCL), PB9(SDA)                  PB8(SCL), PB9(SDA)       |
         +-----------+-----------------------------------+---------------+
                     |                                   |
                     v                                   v
               +-----------+                       +-----------+
               |   DHT20   |                       | OhStem    |
               | I2C: 0x38 |                       | I2C LCD   |
               +-----------+                       | Addr:0x21 |
                                                   +-----------+
```

### 3.0. Bố trí thực tế trên board XNUCLEO-F103RB (LOTUS VN) + Shield đen

| Vị trí trên board | Nhãn in | Cắm thiết bị gì? |
|---|---|---|
| Cạnh **trên**, cổng Micro-USB **bên phải** | **`STLink`** *(gần `LOTUS VN` & nút `RST`)* | **Cắm cáp USB máy tính vào đây** (cấp nguồn + nạp code) |
| Cạnh **trên**, cổng Micro-USB **ở giữa** | `USB` | **Không dùng** khi nạp code |
| Cạnh **trái trên** (cạnh khe vàng `A0`) | Công tắc gạt nguồn | Kiểm tra mức `3.3V` hoặc `5V` (xem mục **3.5**) |
| Hàng **trên cùng** (4 khe **màu vàng**) | `A0`, `A1`, `A2`, `A3` | **Để trống, không cắm** |
| Cột **bên phải**, khe **trắng dưới cùng** | **`D3-D4`** | **Đèn giao thông tuyến 1** (`ACLAB_HCMUT`) |
| Cột **bên phải**, khe **trắng thứ 2 từ dưới** | **`D5-D6`** | **Đèn giao thông tuyến 2** (`ACLAB_HCMUT`) |
| Cột **bên phải**, khe **trắng thứ 3 từ dưới** | **`D7-D8`** | **Module nút nhấn 1** (`SW1=D7` Mode, `SW2=D8` Auto↔Man / `-1s`) |
| Cột **bên phải**, khe **trắng trên cùng** | **`D9-D10`** | **Module nút nhấn 2** (`SW1=D9` Next / `+1s`, `SW2=D10` Save) |
| Cột **bên trái**, 4 khe **màu đỏ** | **`I2C`** *(nối song song nhau)* | Cắm **OhStem I2C LCD (`0x21`)** và **DHT20 (`0x38`)** vào 2 khe bất kỳ |
| Cạnh **trái trên** của shield đen | LED `PWR`, `D13` (`PA5`) | `D13` nháy đều `0.5 s` khi code chạy đúng |

### 3.0b. Thứ tự chân in trực tiếp trên 3 module thực tế *(quan trọng nếu nối dây rời!)*

| Module thực tế | Thứ tự chân trên giắc (trái → phải theo ảnh mặt PCB) | Ghi chú quan trọng |
|---|---|---|
| **Đèn giao thông `ACLAB_HCMUT`** | **`-` (GND) \| `+` (VCC) \| `A` \| `B`** | Bảng mã in trên PCB: `00-OFF`, `01-YEL`, `10-GRE`, `11-RED` (**đã cập nhật trong `traffic_light.c`**) |
| **OhStem I2C LCD (`www.ohstem.vn`)** | **`GND` \| `VCC` \| `SDA` \| `SCL`** | Địa chỉ in trên mạch: **`0x21`** (**đã ưu tiên dò đầu tiên trong `lcd.c`**); mặt sau có biến trở xanh **`CONTRAST`** |
| **Module 2 nút nhấn (`Fn` / `Ctrl`)** | **`SW1` \| `SW2` \| `Vcc` \| `GND`** | Thứ tự ngược chiều với đèn và LCD — **cẩn thận không cắm ngược nếu tự bấm dây rời!** |

### 3.1. Cắm Grove Base Shield lên XNUCLEO-F103RB
1. **Rút nguồn / rút cáp USB** khỏi board trước khi cắm shield.
2. Căn thẳng hai hàng chân Arduino trên **Grove Base Shield** với hai hàng header Arduino cái bên trong của **XNUCLEO-F103RB** (chú ý chiều in chữ trên shield trùng chiều cổng USB/nút Reset).
3. Kiểm tra kỹ hai đầu header để chắc chắn **không cắm lệch chân** (lệch 1 chân có thể chập `5V` vào `GND` hoặc `3V3`).
4. Ấn nhẹ, đều lực cho đến khi shield ngồi khít và phẳng trên board.
5. Kiểm tra công tắc chọn nguồn trên Grove Shield (nếu có gạt `3V3 / 5V`): **để ý mục 3.5** trước khi cấp nguồn cho LCD1602.

### 3.2. Cắm 2 module đèn giao thông
1. Dùng dây Grove 4 pin cắm **Đèn giao thông 1 (Tuyến 1 / `TL1`)** vào khe **`D3`** (sử dụng cặp tín hiệu `D3 = PB3` và `D4 = PB5`).
   - *Lưu ý:* Trên Grove Base Shield chuẩn, một khe 4 pin mang nhãn `D3` thường nối `SIG1 -> D3` và `SIG2 -> D4`.
2. Dùng dây Grove 4 pin cắm **Đèn giao thông 2 (Tuyến 2 / `TL2`)** vào khe **`D5`** (sử dụng cặp tín hiệu `D5 = PB4` và `D6 = PB10`).

### 3.3. Cắm 2 module nút nhấn 2 nút
1. Cắm **Module nút nhấn 1** vào khe **`D7`** (sử dụng cặp tín hiệu `D7 = PA8` = `BTN_0`, `D8 = PA9` = `BTN_1`).
2. Cắm **Module nút nhấn 2** vào khe **`D9`** (sử dụng cặp tín hiệu `D9 = PC7` = `BTN_2`, `D10 = PB6` = `BTN_3`).

### 3.4. Cắm cảm biến DHT20 và LCD1602 I2C
1. Cắm **cảm biến DHT20** vào **1 khe I2C (màu đỏ)** bất kỳ trên shield (`PB8 = SCL`, `PB9 = SDA`).
2. Cắm **màn hình LCD1602 I2C** vào **khe I2C (màu đỏ) còn lại** trên shield.
   - Hai khe I2C trên shield được nối song song cùng bus `I2C1`, nên cắm vào khe đỏ nào cũng hoạt động như nhau.

### 3.5. Kiểm tra dây nguồn/mass và lưu ý điện áp 3.3V / 5V

Thứ tự dây chuẩn trên đầu nối **Grove 4 pin**:

```text
+-----+-----+------+------+
| GND | VCC | SIG1 | SIG2 |   (Khe Digital: D3-D4, D5-D6, D7-D8, D9-D10)
| GND | VCC | SDA  | SCL  |   (Khe I2C màu đỏ: PB9 = SDA, PB8 = SCL)
+-----+-----+------+------+
  Đen   Đỏ   Trắng   Vàng     (màu dây phổ biến, luôn kiểm tra chữ in trên PCB!)
```

> **Lưu ý quan trọng về điện áp 3.3V / 5V:**
> - **STM32F103RB** hoạt động ở mức logic **3.3V**. (Các chân `PB8`, `PB9`, `PB10`, `PA8`, `PA9`, `PC7`, `PB6`, `PB3`, `PB4` đa số đều là 5V-tolerant `FT` trên STM32F103, tuy nhiên **tuyệt đối kiểm tra đúng thứ tự GND – VCC** trước khi cắm nguồn).
> - **LCD1602 I2C** thường **cần nguồn VCC = 5V** thì đèn nền và độ tương phản chữ mới hiển thị rõ (ở 3.3V chữ sẽ rất mờ hoặc không thấy dù vẫn giao tiếp I2C được).
> - **Cảnh báo I2C pull-up khi dùng chung DHT20 và LCD1602:**
>   - Nếu LCD1602 dùng nguồn **5V**, module chuyển đổi I2C (PCF8574) thường gắn sẵn 2 điện trở kéo lên (pull-up `4.7kΩ–10kΩ`) nối lên **5V**. Khi mắc chung bus `I2C1` với **DHT20** (một số bản hoạt động tối đa 3.3V–5.5V, cần xem thông số module của bạn), bus SDA/SCL có thể bị kéo lên ~5V.
>   - Cách an toàn nhất:
>     - Nếu Grove Shield gạt **5V** → kiểm tra module **DHT20** của bạn có hỗ trợ `2.0V–5.5V` không (DHT20 chip gốc hỗ trợ `2.2V–5.5V`, nhưng module có thể khác tùy nhà sản xuất).
>     - Nếu chỉ dùng **3.3V** cho DHT20 và **5V** cho LCD1602 → cấp riêng `5V` cho chân `VCC` của LCD1602 (cùng `GND` chung) và ưu tiên dùng **mạch chuyển mức (level shifter)** hoặc tháo điện trở pull-up 5V trên board PCF8574 của LCD.

### 3.6. Trường hợp mắc bằng breadboard rời (không có Grove Shield)

Nếu không dùng Grove Base Shield, hãy nối dây Dupont trực tiếp từ các chân header trên **XNUCLEO-F103RB** ra breadboard như sau:

| Thiết bị | Chân trên module | Nối tới chân trên XNUCLEO-F103RB |
|---|---|---|
| **Nguồn chung** | Tất cả chân `GND` | Chân **`GND`** của board |
| **Nguồn 3.3V** | `VCC` của DHT20, Nút nhấn (nếu cần), Đèn (nếu dùng 3.3V) | Chân **`3V3`** của board |
| **Nguồn 5V** | `VCC` của LCD1602 I2C | Chân **`5V`** của board |
| **Đèn GT 1 (`TL1`)** | `IN_A` / `SIG1` | **`PB3` (`D3`)** |
| | `IN_B` / `SIG2` | **`PB5` (`D4`)** |
| **Đèn GT 2 (`TL2`)** | `IN_A` / `SIG1` | **`PB4` (`D5`)** |
| | `IN_B` / `SIG2` | **`PB10` (`D6`)** |
| **Nút nhấn 1** | `SW1` / `BTN_0` (`Mode`) | **`PA8` (`D7`)** (MCU đã bật `Pull-Up`) |
| | `SW2` / `BTN_1` (`Auto↔Manual` hoặc `-1s`) | **`PA9` (`D8`)** (MCU đã bật `Pull-Up`) |
| **Nút nhấn 2** | `SW1` / `BTN_2` (`Next` hoặc `+1s`) | **`PC7` (`D9`)** (MCU đã bật `Pull-Up`) |
| | `SW2` / `BTN_3` (`Save`) | **`PB6` (`D10`)** (MCU đã bật `Pull-Up`) |
| **DHT20 + LCD1602** | `SCL` (dùng chung bus) | **`PB8` (`D15`)** |
| | `SDA` (dùng chung bus) | **`PB9` (`D14`)** |

---

## 4. Quy trình nạp code & kiểm thử phần cứng

Thực hiện lần lượt theo **Step 2 & Step 3** trong `Project_Announcement_CO3009.pdf`.

### 4.1. Cấu hình & nạp code an toàn (tránh lỗi khóa chip!)
1. Khi tạo hoặc mở project trong **STM32CubeIDE**, chọn đúng board **`NUCLEO-F103RB`** (`STM32F103RBT6`).
2. **Bắt buộc kiểm tra** trong file `.ioc`: `SYS → Debug →` **`Serial Wire`** (`PA13 = SWDIO`, `PA14 = SWCLK`).
   - *Cảnh báo:* Nếu để `No Debug`, sau lần nạp đầu tiên ST-Link sẽ **không thể kết nối lại** để nạp lần 2 (bị "khóa SWD", phải giữ nút `RESET` khi bấm Run/Flash để cứu chip).
3. Kiểm tra `TIM2`: `Prescaler = 7999`, `Period = 9` (với `APB1 Timer clock = 8 MHz` → tick `10 ms`).
4. Build project (`Ctrl + B`), đảm bảo `0 errors`.
5. Cắm cáp Micro-USB vào cổng **`STLink`** (bên phải cạnh trên board, cạnh chữ `LOTUS VN` — **không** cắm cổng `USB` ở giữa) rồi bấm **Run** (hoặc **Debug**) để nạp firmware.
6. Quan sát dấu hiệu board sống: LED xanh **`D13` / `LD2` (`PA5`)** trên cạnh trái shield nhấp nháy đều mỗi `500 ms` (1 giây 1 chu kỳ sáng/tắt).

### 4.2. Bảng kiểm tra tổ hợp màu đèn (Step 3.2)

**Đã đối chiếu trực tiếp từ chữ in trên PCB module đèn `ACLAB_HCMUT` và cập nhật sẵn trong [`traffic_light.c`](traffic_light/Core/Src/traffic_light.c):**

| `BIT_A` (`A`) | `BIT_B` (`B`) | Chữ in trên PCB (`AB-LED`) | Thiết lập trong `traffic_light.c` | Màu thực tế `TL1` | Màu thực tế `TL2` |
|:---:|:---:|---|---|:---:|:---:|
| `0` | `0` | `00-OFF` | `TL_OFF` (Tắt) | `........` | `........` |
| `0` | `1` | `01-YEL` | `TL_AMBER` (Vàng) | `........` | `........` |
| `1` | `0` | `10-GRE` | `TL_GREEN` (Xanh) | `........` | `........` |
| `1` | `1` | `11-RED` | `TL_RED` (Đỏ) | `........` | `........` |

> **Nếu chạy thực tế mà Vàng và Xanh bị ngược nhau** (do dây cáp Grove đảo thứ tự `A`/`B` giữa khe `D3-D4` và giắc đèn): chỉ cần đổi chỗ giá trị `{ pin_a, pin_b }` của `TL_AMBER` và `TL_GREEN` trong [`traffic_light/Core/Src/traffic_light.c`](traffic_light/Core/Src/traffic_light.c) là xong — không cần sửa file nào khác.

### 4.3. Kiểm tra mức logic nút nhấn (Step 3.3)

Tất cả chân nút nhấn (`PA8, PA9, PC7, PB6`) đã được cấu hình `GPIO_PULLUP` bên trong MCU.

1. Dùng **Live Expressions** trong Debug của STM32CubeIDE hoặc đồng hồ VOM đo điện áp tại chân `D7 (PA8)`:
   - Khi **nhả nút**: điện áp ~`3.3V` (mức logic **`1`**) hay `0V` (**`0`**)?
   - Khi **nhấn giữ nút**: điện áp `0V` (mức logic **`0` = active-low**) hay `3.3V` (**`1` = active-high**)?
2. Ghi nhận lại:
   - Mức khi nhấn nút thực tế: `[ ] 0 (GPIO_PIN_RESET)` &nbsp;&nbsp; `[ ] 1 (GPIO_PIN_SET)`

> **Chỗ cần sửa nếu mức nhấn thực tế là `1` (active-high):**  
> Mở file [`traffic_light/Core/Inc/button.h`](traffic_light/Core/Inc/button.h) và đổi duy nhất một dòng:
> ```c
> #define BUTTON_ACTIVE_LEVEL GPIO_PIN_RESET   // active-low (nhấn = 0)
> ```
> thành:
> ```c
> #define BUTTON_ACTIVE_LEVEL GPIO_PIN_SET     // active-high (nhấn = 1)
> ```

### 4.4. Quét địa chỉ I2C (Step 3.4)

Hệ thống dùng chung bus `I2C1` (`PB8 = SCL`, `PB9 = SDA`) cho **DHT20** và **LCD1602**.

- Địa chỉ 7-bit mong đợi:
  - **DHT20**: cố định **`0x38`** (khi truyền HAL phải dịch trái 1 bit thành `0x70`).
  - **OhStem I2C LCD (`www.ohstem.vn`)**: in sẵn **`0x21`** (dịch trái cho HAL = `0x42`); các module LCD1602 khác thường là `0x27` hoặc `0x3F`.
- Cách kiểm tra bằng code có sẵn:
  - Driver [`lcd.c`](traffic_light/Core/Src/lcd.c) đã cung cấp hàm:
    ```c
    uint8_t found[8];
    uint8_t count = lcd_scan_i2c(found, 8);
    ```
  - Đặt breakpoint ngay sau dòng gọi `lcd_scan_i2c` (hoặc thêm `found` và `count` vào **Live Expressions** khi Debug) để xem danh sách địa chỉ 7-bit phản hồi ACK.
  - Nếu `count == 0`: kiểm tra lại dây `SDA`/`SCL` (có bị cắm ngược không), nguồn `VCC`/`GND` và trở pull-up.
  - Nếu thấy `0x38` → DHT20 đã kết nối tốt.
  - Nếu thấy `0x21` (hoặc `0x27`, `0x3F`) → `lcd_init()` sẽ tự động nhận diện (ưu tiên dò `0x21` trước) và lưu vào biến toàn cục `g_lcd_addr_7bit`.

---

## 5. Hướng dẫn sử dụng 3 chế độ khi demo & Xử lý sự cố

### 5.1. Cách thao tác 3 chế độ khi demo

| Nút bấm | Chân / Module | Mode 1 – Tự động (`AUTO`) | Mode 1 – Thủ công (`MAN`) | Mode 2/3/4 – Cài đặt (`TUNING`: `SET_RED` / `SET_AMBER` / `SET_GREEN`) |
|---|---|---|---|---|
| **`BTN_0`** (`BTN_MODE`) | `D7` (`PA8`), Module 1 `SW1` | Chuyển sang **Mode 2 (`SET_RED`)** | Chuyển sang **Mode 2 (`SET_RED`)** | Chuyển lần lượt: `SET_RED → SET_AMBER → SET_GREEN → AUTO` |
| **`BTN_1`** (`BTN_DEC_TOGGLE`) | `D8` (`PA9`), Module 1 `SW2` | Chuyển sang **Thủ công (`MAN`)** | Quay lại **Tự động (`AUTO`)** | **Giảm thời gian `-1s`** (giữ lâu `>= 1s` sẽ tự lặp mỗi `0.5s`, phạm vi `1–99s`) |
| **`BTN_2`** (`BTN_INC_NEXT`) | `D9` (`PC7`), Module 2 `SW1` | *(Không đổi pha)* | **Chuyển thủ công sang pha kế tiếp** | **Tăng thời gian `+1s`** (giữ lâu `>= 1s` sẽ tự lặp mỗi `0.5s`, phạm vi `1–99s`) |
| **`BTN_3`** (`BTN_SAVE`) | `D10` (`PB6`), Module 2 `SW2` | *(Không dùng)* | *(Không dùng)* | **Lưu (`Save`)** giá trị thời gian mới (LCD hiện `SAVED!`) |

> **Chu kỳ đèn an toàn (không bao giờ 2 tuyến cùng Xanh):**
> `RED-GREEN` → `RED-AMBER` → `GREEN-RED` → `AMBER-RED` → lặp lại.  
> Khi lưu thời gian trong chế độ Tuning, hệ thống tự động ràng buộc **`time_red = time_green + time_amber`**.

**Thông tin hiển thị trên LCD1602:**
- **Dòng 1:** Chế độ hiện tại và đếm ngược/giá trị cài đặt:
  - Ở chế độ `AUTO`, màn hình hiển thị **đếm ngược liền mạch riêng cho Tuyến 1 (`R1`)**: pha Đỏ gộp cả Green+Amber thành một chuỗi duy nhất `AUTO R1 RED 05s..01s`, sau đó chuyển sang `AUTO R1 GRE 03s..01s` và `AUTO R1 YEL 02s..01s`.
  - Ở chế độ `MAN`: `MAN  R1-G2`, `MAN  R1-A2`, `MAN  G1-R2`, `MAN  A1-R2`.
  - Ở chế độ `TUNING`: `SET RED:   05s`, `SET AMBER: 02s`, `SET GREEN: 03s`.
- **Dòng 2:** Nhiệt độ và độ ẩm từ DHT20 (ví dụ: `T:27.5C  H:65%`), hoặc `DHT20: NO RESP` nếu mất kết nối cảm biến, hoặc `SAVED!` ngắn hạn (~`1.5 s`) sau khi nhấn **`BTN_3`** lưu cấu hình.

### 5.2. Bảng xử lý sự cố thường gặp (theo mục B8)

| Hiện tượng / Lỗi | Nguyên nhân thường gặp | Cách khắc phục |
|---|---|---|
| **Nạp code được 1 lần, lần sau báo `Target not found` / không kết nối ST-Link** | Quên bật `SYS → Debug → Serial Wire` trong CubeMX (bị `No Debug`) | Giữ nút đen `RESET` trên board → bấm Flash/Run trong CubeIDE → thả nút `RESET` ngay khi bắt đầu nạp; sau đó bật lại `Serial Wire` trong `.ioc` và sinh lại code. |
| **Đèn giao thông sáng sai màu** (ví dụ muốn Đỏ lại ra Xanh hoặc Vàng) | Thứ tự 2 bit điều khiển trên module đèn khác với bảng mặc định | Chạy bảng kiểm thử ở mục **4.2**, rồi sửa lại bảng tổ hợp bit trong [`traffic_light.c`](traffic_light/Core/Src/traffic_light.c). |
| **Đèn giao thông không sáng hoặc sáng mờ** | Cắm sai khe `D3–D4` / `D5–D6`, lỏng dây Grove hoặc thiếu `GND` chung | Kiểm tra lại vị trí khe trên shield và ấn chặt đầu cắm 4 pin; kiểm tra `GND` nối thông. |
| **Nhấn nút không ăn, hoặc tự kích liên tục khi chưa bấm** | Sai cực tính `active-low / active-high` hoặc chưa bật `Pull-Up` | Kiểm tra theo mục **4.3** và đổi `BUTTON_ACTIVE_LEVEL` trong [`button.h`](traffic_light/Core/Inc/button.h); kiểm tra cấu hình `GPIO_PULLUP` trong `.ioc`. |
| **LCD1602 sáng đèn nền nhưng không có chữ (hoặc toàn ô vuông trắng)** | Biến trở tương phản mặt sau LCD chỉnh sai, hoặc `VCC` mới cấp `3.3V` | Xoay nhẹ **biến trở màu xanh** ở mặt sau module PCF8574 cho đến khi chữ rõ; đảm bảo cấp **`5V`** cho chân `VCC` của LCD1602. |
| **LCD1602 không hiển thị gì (cả đèn nền tắt)** | Mất nguồn, sai địa chỉ I2C hoặc đảo dây `SDA`/`SCL` | Kiểm tra `VCC–GND`, đảo thử `SDA`/`SCL` nếu dùng breadboard, chạy `lcd_scan_i2c()` (mục **4.4**) để xác nhận địa chỉ `0x27` hay `0x3F`. |
| **LCD hiện `DHT20: NO RESP`** | Cắm nhầm khe (không phải khe I2C đỏ), lỏng dây, hoặc thiếu pull-up | Cắm lại DHT20 vào khe I2C màu đỏ; kiểm tra `lcd_scan_i2c()` có thấy địa chỉ **`0x38`** hay không. |
| **Đèn chạy quá nhanh hoặc quá chậm (không đúng 1 giây)** | Sai cấu hình `TIM2` hoặc sai `SYSCLK` / `APB1` clock | Kiểm tra lại `traffic_light.ioc`: `APB1 Timer = 8 MHz`, `Prescaler = 7999`, `Period = 9` → `10 ms` mỗi tick (`TICK_MS = 10`). |
| **Không nạp được code / Windows không nhận ST-Link** | Lỏng cáp USB (hoặc dùng cáp chỉ sạc, không truyền dữ liệu) | Thay cáp Micro/Mini-USB có truyền dữ liệu, kiểm tra Device Manager có mục **STMicroelectronics STLink**. |
