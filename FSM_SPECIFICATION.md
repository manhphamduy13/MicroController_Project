# BTL CO3009 – Sơ Đồ Thiết Kế Finite State Machines (FSM)

Tài liệu này tổng hợp **toàn bộ hình ảnh thiết kế các máy trạng thái (FSM)** của hệ thống đèn giao thông, không chứa mã code, giúp các thành viên trong nhóm (Mạnh, Hưng, Minh) nhìn vào là có thể hình dung và thống nhất logic thực hiện ngay lập tức.

---

## 🖼️ HÌNH TỔNG HỢP TOÀN BỘ CÁC FSM (ALL-IN-ONE OVERVIEW)

> Mở file ảnh kích thước lớn tại: [docs/fsm_overview.png](docs/fsm_overview.png)

![Sơ Đồ Tổng Hợp Toàn Bộ FSM](docs/fsm_overview.png)

---

## 📌 Bảng Quy Ước 3 Nút Bấm Xuyên Suốt Hệ Thống

| Nút bấm | Thao tác trong Mode 1 (Vận hành) | Thao tác trong Mode 2, 3, 4 (Cài đặt) |
|---|---|---|
| **`button[0]`** | Chuyển chế độ: **Mode 1 $\rightarrow$ Mode 2 $\rightarrow$ Mode 3 $\rightarrow$ Mode 4 $\rightarrow$ Mode 1** | Chuyển sang cài đặt màu tiếp theo hoặc quay về Mode 1 |
| **`button[1]`** | Chuyển đổi qua lại giữa **Automatic** và **Manual** | **Tăng giá trị thời gian** (+1 giây) |
| **`button[2]`** | Khi ở Manual: **Chuyển thủ công sang pha đèn kế tiếp** | **Lưu giá trị thời gian** (Save value) |

---

## 1. Chuyển Đổi Chế Độ Tổng Thể (Top-Level FSM)

Nhấn **`button[0]`** (hoặc `Button_1` trên sơ đồ) để chuyển tuần hoàn qua 4 chế độ chính:

![Chuyển Mode Tổng Thể](docs/fsm_images/01_top_modes.png)

* **Mode 1:** Hoạt động bình thường (gồm 2 chế độ con: Tự động và Thủ công).
* **Mode 2:** Cài đặt thời gian Đèn Đỏ (`SET_RED`).
* **Mode 3:** Cài đặt thời gian Đèn Vàng (`SET_AMBER`).
* **Mode 4:** Cài đặt thời gian Đèn Xanh (`SET_GREEN`).

---

## 2. Mode 1 – Chế Độ Tự Động (Automatic Mode)

Hai tuyến đường luân chuyển tuần hoàn theo chu kỳ thời gian đã cài đặt.

![FSM Chế Độ Tự Động](docs/fsm_images/02_mode1_automatic.png)

* **Chu kỳ đèn:**
  1. `AUTO_RED_GREEN` (Tuyến 1 Đỏ, Tuyến 2 Xanh) $\xrightarrow{\text{hết time\_green}}$ `AUTO_RED_AMBER`
  2. `AUTO_RED_AMBER` (Tuyến 1 Đỏ, Tuyến 2 Vàng) $\xrightarrow{\text{hết time\_amber}}$ `AUTO_GREEN_RED`
  3. `AUTO_GREEN_RED` (Tuyến 1 Xanh, Tuyến 2 Đỏ) $\xrightarrow{\text{hết time\_green}}$ `AUTO_AMBER_RED`
  4. `AUTO_AMBER_RED` (Tuyến 1 Vàng, Tuyến 2 Đỏ) $\xrightarrow{\text{hết time\_amber}}$ `AUTO_RED_GREEN`
* **Chuyển chế độ:**
  * Bấm **`button[0]`** ở bất kỳ trạng thái nào $\rightarrow$ Nhảy sang **Mode 2**.
  * Bấm **`button[1]`** ở bất kỳ trạng thái nào $\rightarrow$ Nhảy sang **Mode 1 - Manual**.

---

## 3. Mode 1 – Chế Độ Thủ Công (Manual Mode)

Đèn giữ nguyên trạng thái cho đến khi người điều khiển bấm **`button[2]`** để đổi pha.

![FSM Chế Độ Thủ Công](docs/fsm_images/03_mode1_manual.png)

* **Luân chuyển pha bằng nút:**
  * `MANUAL_RED_GREEN` $\xrightarrow{\text{button[2]}}$ `MANUAL_RED_AMBER` $\xrightarrow{\text{button[2]}}$ `MANUAL_GREEN_RED` $\xrightarrow{\text{button[2]}}$ `MANUAL_AMBER_RED` $\xrightarrow{\text{button[2]}}$ `MANUAL_RED_GREEN`
* **Chuyển chế độ:**
  * Bấm **`button[1]`** $\rightarrow$ Quay lại **Mode 1 - Automatic**.
  * Bấm **`button[0]`** $\rightarrow$ Nhảy sang **Mode 2**.

---

## 4. Mode 2 – Cài Đặt Thời Gian Đèn Đỏ (SET_RED)

![FSM Cài Đặt Đèn Đỏ](docs/fsm_images/04_mode2_set_red.png)

* **Bấm `button[1]`:** Nhảy vào trạng thái `Increase Value` để tăng thời gian (+1 giây mỗi lần bấm).
* **Bấm `button[2]`:** Chuyển sang `Save value` để xác nhận lưu giá trị mới vào biến cấu hình.
* **Bấm `button[0]`:** Hoàn tất/bỏ qua, chuyển sang **Mode 3** (`SET_AMBER`).

---

## 5. Mode 3 – Cài Đặt Thời Gian Đèn Vàng (SET_AMBER)

![FSM Cài Đặt Đèn Vàng](docs/fsm_images/05_mode3_set_amber.png)

* **Bấm `button[1]`:** Tăng giá trị thời gian đèn vàng.
* **Bấm `button[2]`:** Lưu giá trị thời gian đèn vàng.
* **Bấm `button[0]`:** Chuyển tiếp sang **Mode 4** (`SET_GREEN`).

---

## 6. Mode 4 – Cài Đặt Thời Gian Đèn Xanh (SET_GREEN)

![FSM Cài Đặt Đèn Xanh](docs/fsm_images/06_mode4_set_green.png)

* **Bấm `button[1]`:** Tăng giá trị thời gian đèn xanh.
* **Bấm `button[2]`:** Lưu giá trị thời gian đèn xanh.
* **Bấm `button[0]`:** Hoàn thành toàn bộ quá trình cài đặt, hệ thống tự động quay trở lại **Mode 1 - Automatic** để vận hành bình thường.
