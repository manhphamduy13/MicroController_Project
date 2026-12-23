# CO3009 – Hệ thống đèn giao thông hai tuyến đường

**Lớp TN01 · Học kỳ 261 · Giảng viên hướng dẫn: TS. Lê Trọng Nhân**

## Nội dung nộp

- [`traffic_light/`](traffic_light/) — project STM32CubeIDE chứa firmware.
- [`report.pdf`](report.pdf) — báo cáo bài tập lớn.


## Mô tả

Bài tập triển khai hệ thống điều khiển đèn giao thông cho hai tuyến đường trên board X-NUCLEO-F103RB (STM32F103RB). Firmware sử dụng TIM2 để tạo tick 10 ms, bộ lập lịch hợp tác, ba máy trạng thái Auto/Manual/Tuning, nút nhấn, LED giao thông, cảm biến DHT20 và LCD1602.

## Chức năng chính

- Chế độ **Auto**: tự động chạy bốn pha giao thông.
- Chế độ **Manual**: điều khiển chuyển pha thủ công.
- Chế độ **Tuning**: chỉnh thời lượng Đỏ, Vàng và Xanh.
- Đọc nhiệt độ, độ ẩm DHT20 và hiển thị trên LCD.
- Dùng hàng đợi tác vụ trễ tương đối với độ phức tạp O(1) cho `SCH_Update()`.

Thời lượng mặc định: Đỏ 5 giây, Vàng 2 giây và Xanh 3 giây.

## Ánh xạ phần cứng

| Thiết bị | Chân Arduino | Chân STM32 |
|---|---|---|
| Đèn tuyến 1 | D3, D4 | PB3, PB5 |
| Đèn tuyến 2 | D5, D6 | PB4, PB10 |
| Nút chế độ D7 | D7 | PA8 |
| Nút chế độ/giảm D8 | D8 | PA9 |
| Nút pha/tăng D9 | D9 | PC7 |
| Nút lưu D10 | D10 | PB6 |
| DHT20 và LCD I2C | I2C1 | PB8 (SCL), PB9 (SDA) |

Mỗi cụm đèn dùng hai bit A/B:

| A/B | 00 | 01 | 10 | 11 |
|---|---|---|---|---|
| Trạng thái | Tắt | Vàng | Xanh | Đỏ |

## Cách mở và nạp firmware

1. Mở **STM32CubeIDE**.
2. Chọn **File → Import → General → Existing Projects into Workspace**.
3. Chọn thư mục [`traffic_light/`](traffic_light/), nơi chứa `.project` và `.cproject`.
4. Chọn project `traffic_light` rồi bấm **Finish**.
5. Chọn cấu hình **Debug**, sau đó chọn **Project → Clean** và **Build Project**.
6. Nạp tệp `traffic_light/Debug/traffic_light.elf` bằng **STM32CubeProgrammer** qua ST-LINK/SWD.

## Cấu trúc mã nguồn

- `traffic_light/Core/Inc/` — các file header.
- `traffic_light/Core/Src/` — mã nguồn ứng dụng và khởi tạo STM32.
- `traffic_light/Drivers/` — thư viện HAL và CMSIS.
- `traffic_light/traffic_light.ioc` — cấu hình STM32CubeMX.

Các file chính:

- `main.c`: khởi tạo hệ thống, đăng ký tác vụ và vòng lặp chính.
- `global.c/h`: biến dùng chung, chân phần cứng và ràng buộc thời gian.
- `scheduler.c/h`: bộ lập lịch hợp tác.
- `fsm_automatic.c/h`, `fsm_manual.c/h`, `fsm_tuning.c/h`: máy trạng thái.
- `button.c/h`: xử lý nút nhấn.
- `traffic_light.c/h`: điều khiển hai cụm đèn.
- `dht20.c/h`, `lcd.c/h`: đọc cảm biến và hiển thị LCD.

## Tài liệu

Xem [`report.pdf`](report.pdf) để biết đầy đủ thiết kế phần cứng, kiến trúc phần mềm, máy trạng thái, quy trình nạp và kết quả kiểm thử.
