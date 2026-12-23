# Máy trạng thái đèn giao thông

[Chương 4 trong báo cáo](report/report.pdf) chứa sơ đồ và bảng chuyển trạng thái. Mã điều phối nằm trong [main.c](traffic_light/Core/Src/main.c). Mỗi 10 ms, `fsm_run_all()` gọi một trong ba FSM.

## Vận hành

Sau `SYS_INIT`, hệ thống vào `AUTO_RED_GREEN`. D8 đổi qua lại giữa hai cột trên cùng hàng. Auto nạp đủ thời lượng pha khi quay lại. D9 trong Manual chuyển xuống hàng tiếp theo và quay vòng sau hàng cuối.

| Auto | Manual | Tuyến 1 / Tuyến 2 | Điều kiện chuyển trong Auto |
|---|---|---|---|
| AUTO_RED_GREEN | MAN_RED_GREEN | Đỏ / Xanh | Hết thời gian Xanh |
| AUTO_RED_AMBER | MAN_RED_AMBER | Đỏ / Vàng | Hết thời gian Vàng |
| AUTO_GREEN_RED | MAN_GREEN_RED | Xanh / Đỏ | Hết thời gian Xanh |
| AUTO_AMBER_RED | MAN_AMBER_RED | Vàng / Đỏ | Hết thời gian Vàng |

## Chỉnh thời gian

D7 từ Auto hoặc Manual chuyển sang `MODE_SET_RED`, xóa bộ đếm pha và bắt đầu nháy. D7 tiếp tục chuyển qua `MODE_SET_AMBER`, `MODE_SET_GREEN` rồi về `AUTO_RED_GREEN`. Đỏ và Vàng nháy cả hai tuyến. Khi chỉnh Xanh, tuyến 1 nháy và tuyến 2 tắt. Mỗi nửa chu kỳ dài 250 ms.

D8 giảm và D9 tăng giá trị tạm. D10 áp dụng [ràng buộc thời lượng](traffic_light/Core/Src/global.c) trước khi ghi vào RAM. D7 bỏ thay đổi chưa lưu. Cấu hình mặc định được khôi phục khi reset.

[Auto](traffic_light/Core/Src/fsm_automatic.c) · [Manual](traffic_light/Core/Src/fsm_manual.c) · [Tuning](traffic_light/Core/Src/fsm_tuning.c)
