# ĐẶC TẢ HỆ THỐNG FSM: ĐIỀU KHIỂN ĐÈN GIAO THÔNG (TRAFFIC LIGHT CONTROLLER)

Tài liệu này mô tả thiết kế Máy trạng thái hữu hạn (FSM) đã được chuẩn hóa cho hệ thống điều khiển đèn giao thông 4 chế độ (Modes), tối ưu hóa theo chuẩn Mealy/UML Statechart để sẵn sàng triển khai trên vi điều khiển (như STM32).

## 1. Các Điểm Cần Hiệu Chỉnh Từ Sơ Đồ Gốc

Trước khi đi vào chi tiết, có 3 lỗi logic/thiết kế trong sơ đồ gốc đã được sửa lại trong đặc tả này:

1. **Đồng nhất nút chuyển Mode:** Sơ đồ 1 ghi nút chuyển chế độ là `Button_1`, nhưng các sơ đồ chi tiết (2, 3, 4, 5, 6) đều dùng `button[0]`. Tài liệu này thống nhất dùng **`button[0]`** cho toàn hệ thống.

2. **Sửa lỗi Timer ở Mode 1 (Automatic):** Ở nhánh chuyển từ `AUTO_GREEN_RED` sang `AUTO_AMBER_RED`, sơ đồ gốc đang ghi nhầm là `time_amber`. Đúng logic đèn giao thông phải là hết **`time_green`** thì đèn Xanh mới chuyển sang Vàng (`AUTO_AMBER_RED`).

3. **Loại bỏ State thừa ở Mode 2, 3, 4:** Gộp các thao tác tăng, giảm và lưu giá trị thành hành động (**Action**) trên nhánh lặp (Self-loop) của từng state `SET_RED`, `SET_AMBER`, `SET_GREEN` để tránh lỗi cộng/trừ dồn giá trị theo chu kỳ vòng lặp.

## 2. Quy Ước Nút Nhấn (Button Mapping)

| Nút nhấn | Chức năng ở Mode 1 (Auto) | Chức năng ở Mode 1 (Manual) | Chức năng ở Mode 2, 3, 4 (Tuning) | 
| ----- | ----- | ----- | ----- | 
| **`button[0]`** | Chuyển sang Mode 2 (`SET_RED`) | Chuyển sang Mode 2 (`SET_RED`) | Chuyển sang Mode kế tiếp (2 $\rightarrow$ 3 $\rightarrow$ 4 $\rightarrow$ 1) | 
| **`button[1]`** | Chuyển sang Mode 1 (Manual) | Quay lại Mode 1 (Automatic) | Giảm giá trị thời gian tạm (`temp_val--`) | 
| **`button[2]`** | *Không sử dụng* | Chuyển thủ công sang pha đèn tiếp theo | Tăng giá trị thời gian tạm (`temp_val++`) | 
| **`button[3]`** | *Không sử dụng* | *Không sử dụng* | Lưu giá trị thời gian mới (`duration = temp_val`) | 

## 3. Cấp 1: Top-Level 4-Mode Controller

Hệ thống vận hành theo chu trình khép kín gồm 4 Mode chính. Sự kiện chuyển đổi giữa các Mode luôn được kích hoạt bởi **`button[0]`**:

* **Khởi tạo (`Init`):** Hệ thống vào mặc định **`Mode 1` (Automatic)**.

* **`Mode 1`** $\xrightarrow{\text{button[0]}}$ **`Mode 2`** (Chỉnh thời gian đèn Đỏ).

* **`Mode 2`** $\xrightarrow{\text{button[0]}}$ **`Mode 3`** (Chỉnh thời gian đèn Vàng).

* **`Mode 3`** $\xrightarrow{\text{button[0]}}$ **`Mode 4`** (Chỉnh thời gian đèn Xanh).

* **`Mode 4`** $\xrightarrow{\text{button[0]}}$ **`Mode 1`** (Quay lại chạy tự động với các thông số mới).

## 4. Cấp 2: Chi Tiết Chuyển Trạng Thái Từng Mode

### 4.1. Mode 1 – Automatic Traffic Control (Chạy tự động)

Đèn giao thông hai hướng (Hướng 1 – Hướng 2) tự động chuyển pha dựa trên bộ đếm thời gian (`time_green`, `time_amber`).

* **Trạng thái khởi đầu (`Entry`):** `AUTO_RED_GREEN` (Hướng 1 Đỏ, Hướng 2 Xanh; nạp timer = `time_green`).

| Trạng thái hiện tại | Sự kiện (Event) | Hành động (Action) | Trạng thái kế tiếp | 
| ----- | ----- | ----- | ----- | 
| `AUTO_RED_GREEN` | `timer_flag` (hết `time_green`) | Nạp timer = `time_amber` | `AUTO_RED_AMBER` | 
| `AUTO_RED_AMBER` | `timer_flag` (hết `time_amber`) | Nạp timer = `time_green` | `AUTO_GREEN_RED` | 
| `AUTO_GREEN_RED` | `timer_flag` (hết `time_green`) | Nạp timer = `time_amber` | `AUTO_AMBER_RED` | 
| `AUTO_AMBER_RED` | `timer_flag` (hết `time_amber`) | Nạp timer = `time_green` | `AUTO_RED_GREEN` | 
| **Bất kỳ state Auto nào** | `button[1]` | Tắt timer đếm tự động | `Mode 1 – Manual` *(giữ pha tương ứng hoặc về `MANUAL_RED_GREEN`)* | 
| **Bất kỳ state Auto nào** | `button[0]` | Nạp `temp_red = red_duration` | `Mode 2` (`SET_RED`) | 

### 4.2. Mode 1 – Manual Traffic Control (Điều khiển thủ công)

Tạm dừng bộ đếm thời gian tự động. Người dùng chủ động chuyển từng pha đèn bằng **`button[2]`**.

| Trạng thái hiện tại | Sự kiện (Event) | Hành động (Action) | Trạng thái kế tiếp | 
| ----- | ----- | ----- | ----- | 
| `MANUAL_RED_GREEN` | `button[2]` | Cập nhật LED (Đỏ - Vàng) | `MANUAL_RED_AMBER` | 
| `MANUAL_RED_AMBER` | `button[2]` | Cập nhật LED (Xanh - Đỏ) | `MANUAL_GREEN_RED` | 
| `MANUAL_GREEN_RED` | `button[2]` | Cập nhật LED (Vàng - Đỏ) | `MANUAL_AMBER_RED` | 
| `MANUAL_AMBER_RED` | `button[2]` | Cập nhật LED (Đỏ - Xanh) | `MANUAL_RED_GREEN` | 
| **Bất kỳ state Manual nào** | `button[1]` | Khởi động lại timer | `Mode 1 – Automatic` *(về `AUTO_RED_GREEN` hoặc pha tương ứng)* | 
| **Bất kỳ state Manual nào** | `button[0]` | Nạp `temp_red = red_duration` | `Mode 2` (`SET_RED`) | 

### 4.3. Mode 2, 3, 4 – Duration Tuning (Cài đặt thời gian đèn)

Cả 3 chế độ cài đặt đều dùng chung một mẫu cấu trúc FSM gọn nhẹ (1 State duy nhất cho mỗi Mode, xử lý giảm/tăng/lưu bằng 3 nhánh Self-loop). Trong lúc ở các Mode này, đèn LED tương ứng (Đỏ / Vàng / Xanh) sẽ nhấp nháy ở tần số 2Hz để báo hiệu.

#### Mode 2: Chỉnh đèn Đỏ (`SET_RED`)

* **Entry:** `temp_red = red_duration`

* **Self-loop 1 (Giảm):** `button[1]` / `temp_red = (temp_red == 1) ? 99 : temp_red - 1` *(giảm từ 99 xuống 1, quay vòng)*

* **Self-loop 2 (Tăng):** `button[2]` / `temp_red = (temp_red % 99) + 1` *(tăng từ 1 lên 99, quay vòng)*

* **Self-loop 3 (Lưu):** `button[3]` / `red_duration = temp_red` *(lưu giá trị mới)*

* **Exit:** `button[0]` $\rightarrow$ Chuyển sang **`SET_AMBER`** *(nếu chưa bấm `button[3]`, giá trị `temp_red` sẽ bị hủy)*.

#### Mode 3: Chỉnh đèn Vàng (`SET_AMBER`)

* **Entry:** `temp_amber = amber_duration`

* **Self-loop 1 (Giảm):** `button[1]` / `temp_amber = (temp_amber == 1) ? 99 : temp_amber - 1`

* **Self-loop 2 (Tăng):** `button[2]` / `temp_amber = (temp_amber % 99) + 1`

* **Self-loop 3 (Lưu):** `button[3]` / `amber_duration = temp_amber`

* **Exit:** `button[0]` $\rightarrow$ Chuyển sang **`SET_GREEN`**.

#### Mode 4: Chỉnh đèn Xanh (`SET_GREEN`)

* **Entry:** `temp_green = green_duration`

* **Self-loop 1 (Giảm):** `button[1]` / `temp_green = (temp_green == 1) ? 99 : temp_green - 1`

* **Self-loop 2 (Tăng):** `button[2]` / `temp_green = (temp_green % 99) + 1`

* **Self-loop 3 (Lưu):** `button[3]` / `green_duration = temp_green`

* **Exit:** `button[0]` $\rightarrow$ Quay lại **`Mode 1 – Automatic`** (`AUTO_RED_GREEN`).

## 5. Lưu Ý Quan Trọng Khi Triển Khai Code

* **Ràng buộc thời gian vật lý:** Trong giao thông 2 chiều, thời gian đèn Đỏ của hướng này phải bằng tổng thời gian đèn Xanh và đèn Vàng của hướng kia:
  

  $$
  T_{\text{red}} = T_{\text{green}} + T_{\text{amber}}
  $$

  
  Khi thoát khỏi Mode 4 để quay lại Mode 1, bạn nên thêm một bước kiểm tra (validation). Nếu người dùng chỉnh sai ràng buộc này (ví dụ $T_{\text{red}} \neq T_{\text{green}} + T_{\text{amber}}$), hệ thống có thể tự động cân bằng lại (ví dụ gán lại $T_{\text{red}} = T_{\text{green}} + T_{\text{amber}}$) hoặc giữ nguyên cấu hình cũ để tránh hiện tượng hai hướng cùng bật đèn Xanh gây xung đột.

* **Bắt cạnh nút nhấn (Edge Detection):** Mọi sự kiện `button[0]`, `button[1]`, `button[2]`, `button[3]` phải được xử lý qua hàm chống dội (debounce) và chỉ kích hoạt 1 lần duy nhất tại thời điểm nhấn xuống (rising/falling edge).