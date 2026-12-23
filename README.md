# CO3009 – Hệ thống đèn giao thông hai tuyến đường

**TN01 · Học kỳ 261 · GVHD TS. Lê Trọng Nhân**

[Đọc báo cáo PDF](report/report.pdf) · [Đấu nối phần cứng](WIRING_GUIDE.md) · [Chuyển trạng thái](fsm.md) · [Biên dịch báo cáo](report/README.md)

## 1. Tổng quan

Firmware cho XNUCLEO-F103RB (STM32F103RB). TIM2 tạo tick 10 ms. Bộ lập lịch hợp tác dùng hàng đợi trễ tương đối, với SCH_Update() chạy trong ngắt có độ phức tạp O(1). Hệ thống điều khiển hai tuyến tại một giao lộ, đọc DHT20 và hiển thị trên LCD1602.

<img src="report/graphics/vxl/demo_auto_r1_red.jpg" width="480" alt="Kit XNUCLEO-F103RB đang chạy chế độ tự động">

## 2. Thành viên

| Họ tên | MSSV | Phụ trách chính | Đóng góp |
|---|---|---|---|
| Phạm Duy Mạnh | 2414109 | Scheduler, ba FSM, driver đèn và nút, kiểm tra chuyển pha | 50% |
| Đoàn Hiếu Minh | 2412036 | Phần cứng, DHT20, LCD, xử lý sự cố, kiểm thử và báo cáo | 50% |

## 3. Chức năng

- **Auto** chạy bốn pha. Mỗi tuyến có 3 s xanh, 2 s vàng và 5 s đỏ theo mặc định.
- **Manual** giữ pha hiện tại đến khi người dùng nhấn nút đổi pha hoặc đổi chế độ.
- **Tuning** cho phép chỉnh từng màu và kiểm tra thời lượng khi lưu.

## 4. Kết nối phần cứng

| Cổng | Chân MCU | Chức năng |
|---|---|---|
| D3, D4 | PB3, PB5 | A, B của tuyến 1 |
| D5, D6 | PB4, PB10 | A, B của tuyến 2 |
| D7 | PA8 | Từ Auto hoặc Manual vào chỉnh Đỏ → Vàng → Xanh → Auto |
| D8 | PA9 | Auto ↔ Manual, hoặc giảm 1 giây khi chỉnh |
| D9 | PC7 | Sang pha tiếp theo trong Manual, hoặc tăng 1 giây khi chỉnh |
| D10 | PB6 | Lưu cấu hình hiện tại vào RAM khi chỉnh |
| I2C1 | PB8, PB9 | SCL, SDA cho DHT20 (0x38) và LCD1602 (0x21 trên kit thử nghiệm) |

Hai bit A/B của mỗi cụm đèn có bốn giá trị.

| A/B | 00 | 01 | 10 | 11 |
|---|---|---|---|---|
| Màu | Tắt | Vàng | Xanh | Đỏ |

## 5. Kiến trúc phần mềm

TIM2 gọi `SCH_Update()` trong ngắt. Vòng lặp chính gọi `SCH_Dispatch_Tasks()`. Hàm `fsm_run_all()` chọn một FSM dựa trên `g_status`. Các FSM điều khiển đèn và đọc sự kiện qua module hỗ trợ. DHT20 tách bước gửi lệnh và đọc kết quả, còn từng giao dịch I2C vẫn đồng bộ.

## 6. Lịch tác vụ

| Tác vụ | Trễ đầu | Chu kỳ |
|---|---:|---:|
| `timerRun` | 0 ms | 10 ms |
| `button_reading` | 0 ms | 10 ms |
| `fsm_run_all` | 10 ms | 10 ms |
| `dht20_task` | 20 ms | 100 ms |
| `lcd_task` | 30 ms | 250 ms |
| `heartbeat_led_task` | 50 ms | 500 ms |
| `startup_oneshot_task` | 2000 ms | Một lần |

## 7. Build và nạp

Nếu dùng Git, tài khoản cần quyền đọc repository riêng tư.

```bash
git clone https://github.com/manhphamduy13/MicroController_Project.git
```

1. Mở STM32CubeIDE, chọn **File → Import → General → Existing Projects into Workspace**. Chọn trực tiếp thư mục **traffic_light/** chứa cả .project và .cproject, chọn project traffic_light rồi Finish.
2. **Build trực tiếp từ mã C có sẵn. Không chọn Generate Code từ traffic_light.ioc.** Cấu hình clock trong .ioc dùng HSE/PLL. Bản đã chạy trên kit chọn HSI 8 MHz trong SystemClock_Config() của Core/Src/main.c. Sinh lại mã có thể ghi đè cấu hình này.
3. Chọn cấu hình **Debug**, sau đó **Project → Clean** và **Build Project**. Tệp cần nạp là `traffic_light/Debug/traffic_light.elf`.
4. Nối máy tính với cổng ST-LINK của kit bằng cáp USB dữ liệu. Mở STM32CubeProgrammer, chọn ST-LINK, giao tiếp SWD, bấm **Connect** và kiểm tra đúng STM32F103RB.
5. Trong **Erasing & Programming**, mở tệp .elf vừa build, chọn **Verify programming** và **Run after programming**, bấm **Start Programming**. Sau khi xác minh thành công, chọn **Disconnect**.
6. Reset và kiểm tra. Tuyến 1 đỏ, tuyến 2 xanh. LD2 đảo mỗi 500 ms. PC9 đảo một lần sau 200 tick kể từ khi chạy bộ lập lịch. Dòng dưới LCD hiển thị nhiệt độ và độ ẩm khi có mẫu hợp lệ.

## 8. Vận hành

- Pha mặc định theo thứ tự tuyến 1 / tuyến 2 lần lượt là Đỏ/Xanh 3 s, Đỏ/Vàng 2 s, Xanh/Đỏ 3 s, Vàng/Đỏ 2 s.
- D8 giữ nguyên cặp màu khi đổi Auto ↔ Manual. Khi quay lại Auto, pha hiện tại chạy lại đủ thời lượng.
- Trong chế độ chỉnh, giữ D8 hoặc D9 từ 1 s để lặp mỗi 0,5 s. Nhấn D10 trước khi chuyển màu bằng D7. LCD báo SAVED! khi lưu. D7 bỏ phần chỉnh chưa lưu.
- Khi lưu, Đỏ = Xanh + Vàng. Đỏ từ 2 đến 99 s, mỗi màu còn lại từ 1 đến 98 s. Ví dụ với Vàng 2 s, đặt Đỏ 6 s thì Xanh thành 4 s. Reset trả về mặc định.
- Khi chỉnh Xanh, chỉ tuyến 1 nháy, tuyến 2 tắt. Khi chỉnh Đỏ hoặc Vàng, cả hai tuyến cùng nháy màu đang chỉnh.

**Thử nhanh** — Reset, nhấn D7, nhấn D9 ba lần, nhấn D10 và quan sát SAVED! Nhấn D7 ba lần nữa để về Auto. Thời gian Đỏ, Xanh và Vàng lần lượt là 8, 6 và 2 giây. Nếu không lưu bằng D10, D7 bỏ giá trị tạm.

## 9. Cấu trúc

- `traffic_light/Core/Inc` và `traffic_light/Core/Src` chứa khai báo và mã C. Xem main.c để biết danh sách tác vụ, global.h để tra chân và global.c để kiểm tra thời lượng.
- scheduler.c quản lý tác vụ định kỳ và one-shot. SCH_Delete_Task trả ERROR_NONE (0) khi xóa thành công, khác quy ước boolean của mã mẫu.
- fsm_automatic.c, fsm_manual.c, fsm_tuning.c xử lý ba chế độ. button.c, software_timer.c, traffic_light.c, dht20.c và lcd.c cung cấp các module hỗ trợ.
- `traffic_light/Drivers` chứa HAL và CMSIS. `report/` chứa báo cáo.

## 10. Tài liệu

[Báo cáo](report/report.pdf) bao gồm cấu hình xung nhịp, thuật toán lập lịch, sơ đồ FSM, quy trình nạp và kết quả trên mạch. [Mã nguồn LaTeX](report/report.tex) dùng XeLaTeX. Các hình trong `docs/` là bản phác thảo thiết kế. Xem Chương 4 trong PDF để đối chiếu với bản firmware hiện tại.
