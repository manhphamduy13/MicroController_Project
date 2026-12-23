# Thiết kế Máy trạng thái (FSM) – CO3009 Traffic Light System

Tài liệu này mô tả chính xác toàn bộ máy trạng thái (FSM) đang triển khai trong mã nguồn thực tế. Mỗi `10 ms`, `fsm_run_all()` trong [main.c](traffic_light/Core/Src/main.c) gọi đúng một FSM tương ứng với giá trị `g_status`:

- **Automatic:** [fsm_automatic.c](traffic_light/Core/Src/fsm_automatic.c)
- **Manual:** [fsm_manual.c](traffic_light/Core/Src/fsm_manual.c)
- **Tuning:** [fsm_tuning.c](traffic_light/Core/Src/fsm_tuning.c)

Cả ba tệp FSM đều **không gọi trực tiếp `HAL_*`**; toàn bộ thao tác phần cứng đi qua `traffic_light`, `button` và `software_timer`. Sơ đồ chi tiết và phân tích mở rộng có trong [Chương 4 của báo cáo](report/report.pdf).

---

## 1. Quy ước nút nhấn

| Nút | Chân | Macro trong code | Mode 1 – Auto | Mode 1 – Manual | Mode 2/3/4 – Tuning |
|---|---|---|---|---|---|
| **D7** | `PA8` | `BTN_MODE` | Sang `MODE_SET_RED` | Sang `MODE_SET_RED` | Chuyển `SET_RED → SET_AMBER → SET_GREEN → AUTO_RED_GREEN` (bỏ thay đổi chưa lưu) |
| **D8** | `PA9` | `BTN_DEC_TOGGLE` | Sang Manual (giữ nguyên pha) | Về Auto (giữ nguyên pha) | Giảm `-1 s` (nhấn giữ tự lặp, quay vòng `1 → 99`) |
| **D9** | `PC7` | `BTN_INC_NEXT` | — | Chuyển sang pha kế tiếp | Tăng `+1 s` (nhấn giữ tự lặp, quay vòng `99 → 1`) |
| **D10** | `PB6` | `BTN_SAVE` | — | — | Lưu cấu hình (`global_enforce_timing()` + bật thông báo `SAVED!`) |

---

## 2. Chuyển đổi chế độ tổng thể (Top-Level)

```mermaid
stateDiagram-v2
    [*] --> SYS_INIT
    SYS_INIT --> Mode_1: khởi tạo
    Mode_1 --> MODE_SET_RED: BTN_MODE (D7)
    MODE_SET_RED --> MODE_SET_AMBER: BTN_MODE (D7)
    MODE_SET_AMBER --> MODE_SET_GREEN: BTN_MODE (D7)
    MODE_SET_GREEN --> Mode_1: BTN_MODE (D7) → AUTO_RED_GREEN
```

- **Mode 1:** Vận hành bình thường, chuyển qua lại giữa `AUTO_*` và `MAN_*` bằng **`BTN_DEC_TOGGLE` (D8)**.
- **Mode 2 (`MODE_SET_RED`):** Cài đặt thời gian đèn Đỏ, nháy Đỏ cả 2 tuyến.
- **Mode 3 (`MODE_SET_AMBER`):** Cài đặt thời gian đèn Vàng, nháy Vàng cả 2 tuyến.
- **Mode 4 (`MODE_SET_GREEN`):** Cài đặt thời gian đèn Xanh, **chỉ nháy Xanh tuyến 1, tuyến 2 tắt** (tránh 2 tuyến cùng Xanh).

---

## 3. Mode 1 – Automatic & Manual

Bốn pha đèn an toàn lặp khép kín theo đúng thứ tự (không bao giờ hai tuyến cùng `TL_GREEN`):

| Trạng thái Auto | Trạng thái Manual | Tuyến 1 / Tuyến 2 | Chuyển tiếp trong Auto | Chuyển tiếp trong Manual |
|---|---|---|---|---|
| `AUTO_RED_GREEN` | `MAN_RED_GREEN` | Đỏ / Xanh | Hết `g_time_green_ms` → `AUTO_RED_AMBER` | `D9` → `MAN_RED_AMBER` |
| `AUTO_RED_AMBER` | `MAN_RED_AMBER` | Đỏ / Vàng | Hết `g_time_amber_ms` → `AUTO_GREEN_RED` | `D9` → `MAN_GREEN_RED` |
| `AUTO_GREEN_RED` | `MAN_GREEN_RED` | Xanh / Đỏ | Hết `g_time_green_ms` → `AUTO_AMBER_RED` | `D9` → `MAN_AMBER_RED` |
| `AUTO_AMBER_RED` | `MAN_AMBER_RED` | Vàng / Đỏ | Hết `g_time_amber_ms` → `AUTO_RED_GREEN` | `D9` → `MAN_RED_GREEN` |

```mermaid
stateDiagram-v2
    state "Mode 1 – Automatic" as AUTO {
        [*] --> AUTO_RED_GREEN
        AUTO_RED_GREEN --> AUTO_RED_AMBER: TIMER_TRAFFIC (green)
        AUTO_RED_AMBER --> AUTO_GREEN_RED: TIMER_TRAFFIC (amber)
        AUTO_GREEN_RED --> AUTO_AMBER_RED: TIMER_TRAFFIC (green)
        AUTO_AMBER_RED --> AUTO_RED_GREEN: TIMER_TRAFFIC (amber)
    }

    state "Mode 1 – Manual" as MAN {
        MAN_RED_GREEN --> MAN_RED_AMBER: BTN_INC_NEXT (D9)
        MAN_RED_AMBER --> MAN_GREEN_RED: BTN_INC_NEXT (D9)
        MAN_GREEN_RED --> MAN_AMBER_RED: BTN_INC_NEXT (D9)
        MAN_AMBER_RED --> MAN_RED_GREEN: BTN_INC_NEXT (D9)
    }

    AUTO --> MAN: BTN_DEC_TOGGLE (D8) (giữ pha)
    MAN --> AUTO: BTN_DEC_TOGGLE (D8) (giữ pha, nạp lại timer)
```

**Lưu ý khi chuyển pha:**
- Ở chế độ `AUTO`, `g_phase_remaining_s` được làm tròn lên theo công thức `(remaining_ms + 999) / 1000` để LCD hiển thị đếm ngược mượt từ đúng giây ban đầu.
- Khi chuyển `AUTO ↔ MAN`, đèn giữ nguyên đúng cặp màu đang sáng; khi quay lại `AUTO`, `TIMER_TRAFFIC` được nạp lại đủ thời lượng của pha tương ứng.

---

## 4. Mode 2, 3, 4 – Tuning (`SET_RED` / `SET_AMBER` / `SET_GREEN`)

Cả ba trạng thái cài đặt dùng chung một quy tắc:

```mermaid
stateDiagram-v2
    [*] --> MODE_SET_RED: D7 từ Auto/Manual
    MODE_SET_RED --> MODE_SET_AMBER: D7 (bỏ tạm chưa lưu)
    MODE_SET_AMBER --> MODE_SET_GREEN: D7 (bỏ tạm chưa lưu)
    MODE_SET_GREEN --> AUTO_RED_GREEN: D7 (bỏ tạm chưa lưu)

    MODE_SET_RED --> MODE_SET_RED: D8 (-1s) / D9 (+1s) / D10 (Save) / 250ms blink
    MODE_SET_AMBER --> MODE_SET_AMBER: D8 (-1s) / D9 (+1s) / D10 (Save) / 250ms blink
    MODE_SET_GREEN --> MODE_SET_GREEN: D8 (-1s) / D9 (+1s) / D10 (Save) / 250ms blink
```

- **Nháy đèn báo (2 Hz):** `TIMER_BLINK = 250 ms` đảo trạng thái đèn mỗi nửa chu kỳ:
  - `MODE_SET_RED`: cả hai tuyến đảo `TL_RED ↔ TL_OFF`.
  - `MODE_SET_AMBER`: cả hai tuyến đảo `TL_AMBER ↔ TL_OFF`.
  - `MODE_SET_GREEN`: tuyến 1 đảo `TL_GREEN ↔ TL_OFF`, tuyến 2 luôn giữ `TL_OFF`.
- **Chỉnh giá trị tạm (`g_temp_*_s`):** nằm trong khoảng `MIN_TIME_SEC..MAX_TIME_SEC` (`1–99 s`), quay vòng khi vượt biên. Hỗ trợ cả nhấn ngắn và nhấn giữ (`isButtonLongPressed`).
- **Lưu cấu hình (`BTN_SAVE` – D10):** gọi `global_enforce_timing(color_id)` trong [global.c](traffic_light/Core/Src/global.c) (`0 = RED`, `1 = AMBER`, `2 = GREEN`) để luôn đảm bảo ràng buộc:

  $$T_{\text{red}} = T_{\text{green}} + T_{\text{amber}}$$

  sau đó ghi `g_time_*_ms` vào RAM và bật `g_save_notice_flag = 1` để LCD hiện `SAVED!`.
- **Thoát bằng `BTN_MODE` (D7):** hủy mọi giá trị tạm chưa lưu. Khi thoát khỏi `MODE_SET_GREEN`, hệ thống kiểm tra lại bất biến `red == green + amber` (nếu lệch sẽ tự chỉnh lại) rồi quay về `AUTO_RED_GREEN`.

---

## 5. Bất biến an toàn & nguyên tắc triển khai

1. **Không bao giờ hai tuyến cùng Xanh:** kể cả trong `AUTO`, `MAN`, lẫn `MODE_SET_GREEN`.
2. **Xóa cờ nút dư khi chuyển trạng thái:** gọi `button_clear_all()` hoặc `button_clear_flag(...)` để tránh kích hoạt nhầm sang trạng thái đích.
3. **Nhánh `default:` an toàn:** cả ba FSM đều đưa hệ thống về `AUTO_RED_GREEN` nếu `g_status` rơi vào giá trị ngoài dự kiến.
4. **Cấu hình mặc định khôi phục khi Reset:** thời lượng lưu trong RAM, không ghi Flash/EEPROM.
