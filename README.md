# CO3009 – Two-Road Traffic Light System

Hệ thống đèn giao thông cho giao lộ hai tuyến đường, triển khai trên board **XNUCLEO-F103RB (STM32F103RB)**.

## 1. Concept

Hệ thống có ba chế độ hoạt động:

- **Automatic:** Hai tuyến đường luân phiên Red–Green–Amber theo thời gian cấu hình; không cho phép hai đường cùng Green.
- **Manual:** Người dùng thay đổi trạng thái đèn bằng push buttons.
- **Tuning:** Người dùng điều chỉnh thời gian Red, Green, Amber bằng buttons; giá trị được hiển thị trên LCD.

Ngoài ra, hệ thống đọc nhiệt độ và độ ẩm từ cảm biến **DHT20** và hiển thị thông tin trên LCD.

## 2. Software Architecture

Thiết kế theo hướng phân tầng, triển khai từ dưới lên:

```text
Application Layer
├── fsm_automatic
├── fsm_manual
└── fsm_tuning
        │
Supporting Modules
├── button          ├── traffic_light
├── software_timer  ├── dht20
└── lcd
        │
Scheduler Layer
└── O(1) Scheduler
        │
Hardware Layer
└── STM32 HAL / GPIO / I2C / TIM2
```

- **Hardware Layer:** Truy cập GPIO, I2C và timer thông qua STM32 HAL.
- **Scheduler Layer:** Quản lý và thực thi các task. `SCH_Update()` được gọi trong ngắt TIM2 mỗi 10 ms và phải có độ phức tạp O(1); hỗ trợ periodic task và one-shot task.
- **Supporting Modules:** Đóng gói thao tác button, đèn giao thông, software timer, DHT20 và LCD.
- **Application Layer:** Ba state machine xử lý Automatic, Manual và Tuning. FSM không gọi trực tiếp hàm HAL mà sử dụng API của supporting modules.

## 3. Recommended Workflow

Giữ nguyên thứ tự triển khai được hướng dẫn trong project:

1. **Group & Repository:** Tạo GitHub repository, thống nhất cấu trúc và quy ước code.
2. **Hardware & IDE:** Tạo project STM32CubeIDE, cấu hình GPIO, I2C1 và TIM2.
3. **Hardware Testing:** Kiểm tra LED, tổ hợp tín hiệu đèn, buttons và I2C devices.
4. **O(1) Scheduler:** Cài đặt và kiểm thử scheduler, bao gồm task định kỳ và one-shot.
5. **Supporting Modules:** Hoàn thiện software timer, button, traffic light, DHT20 và LCD; kiểm thử từng module trên scheduler.
6. **State Machines:** Thiết kế và triển khai ba FSM cùng logic chuyển đổi mode.
7. **System Testing & Submission:** Kiểm thử tích hợp, hoàn thiện report, README và chuẩn bị demo.

## 4. Task Assignment

### Mạnh – System & Scheduler

- Tạo repository, quản lý cấu trúc project và tích hợp hệ thống.
- Tạo project STM32CubeIDE; cấu hình clock, TIM2 và các thiết lập nền tảng.
- Phụ trách `scheduler.c/.h`, `software_timer.c/.h` và `fsm_manual.c/.h`.
- Tích hợp task trong `main.c`, phối hợp quản lý `global.h/.c`.
- Phụ trách phần report về kiến trúc, scheduler và software timer; cập nhật README và tag phiên bản nộp bài.

### Hưng – GPIO & Traffic Light

- Tra cứu pin mapping và kiểm thử GPIO, traffic lights, buttons.
- Phụ trách `button.c/.h`, `traffic_light.c/.h` và `fsm_automatic.c/.h`.
- Kiểm thử debounce, thao tác buttons, chu kỳ đèn và điều kiện hai tuyến đường không cùng Green.
- Phụ trách phần report về hardware, button, traffic light và Automatic mode.

### Minh – Sensor & User Interface

- Kiểm tra kết nối I2C, scan và xác định địa chỉ thiết bị.
- Phụ trách `dht20.c/.h`, `lcd.c/.h` và `fsm_tuning.c/.h`.
- Kiểm thử đọc nhiệt độ/độ ẩm, hiển thị LCD và điều chỉnh thời gian hợp lệ.
- Phụ trách phần report về DHT20, LCD và Tuning mode.

### Công việc chung

Cả ba cùng thống nhất API giữa các module, thiết kế logic chuyển mode, review code chéo và kiểm thử tích hợp. Đặc biệt, phải bảo đảm trạng thái đèn an toàn khi chuyển mode và không để hai tuyến đường cùng Green.

## 5. Hardware Mapping

| Thiết bị | Kết nối trên board |
|---|---|
| Traffic Light 1 | D3–D4 |
| Traffic Light 2 | D5–D6 |
| Button Module 1 | D7–D8 |
| Button Module 2 | D9–D10 |
| DHT20 và LCD | I2C slot |
| On-board LEDs | PA5, PC9 |
| USER button | PC13 |

Cần đối chiếu schematic của board để xác định chân STM32 tương ứng và kiểm tra thực tế tổ hợp tín hiệu của từng cụm đèn.

## 6. Collaboration Rules

- Mỗi thành viên commit bằng tài khoản GitHub cá nhân.
- Phát triển trên feature branch, tạo Pull Request và review trước khi merge vào `dev`.
- Thống nhất API/header trước khi triển khai các module phụ thuộc nhau.
- Mỗi module cần có kiểm thử độc lập; sau đó cả nhóm thực hiện kiểm thử tích hợp.
- FSM không gọi trực tiếp các hàm `HAL_*`; thao tác phần cứng phải đi qua supporting modules.

## 7. Submission

- **Report:** PDF theo `Template_Report_BTL_CO3009.docx`.
- **Source code:** GitHub repository có README hướng dẫn build và flash; ghi rõ commit/tag nộp.
- **Demo:** Trình diễn trực tiếp trên XNUCLEO-F103RB.

**Deadline report và source code:** 04/12/2026.
