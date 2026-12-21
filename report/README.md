# Báo cáo Bài tập lớn Hệ điều hành (CO2018 -- HK261)

Thư mục này chứa mã nguồn LaTeX cho báo cáo **Simple OS (`hk261_ossim_demacOprx`)**.

## 1. Hướng dẫn biên dịch (`pdflatex`)

Chạy `pdflatex` **2 lần** trong thư mục `final-report/` để cập nhật đầy đủ Mục lục, Danh sách hình/bảng và tham chiếu `\ref`:

```bash
cd final-report
pdflatex -interaction=nonstopmode report.tex
pdflatex -interaction=nonstopmode report.tex
```

> Lưu ý: `report.pdf` đã được thêm vào `.gitignore` để tránh xung đột nhị phân khi nhiều thành viên cùng chỉnh sửa. Không push file `.pdf` hoặc các file tạm `.aux`, `.log`, `.toc` lên nhánh chung.

## 2. Phân công nội dung

| Thành viên | File phụ trách | Nội dung chính |
| :--- | :--- | :--- |
| Nhóm / Mem 5 | `sections/01_intro.tex` | Giới thiệu tổng quan, Dual-mode, phân công, thuật ngữ |
| Mem 1 | `sections/02_scheduling.tex` | Bộ lập lịch MLQ, Gantt chart (`sched`, `sched_0`, `sched_1`), câu hỏi tr. 13 |
| Mem 2 & Mem 3 | `sections/03_memory.tex` | Layout macOS, Paging 5 cấp 64-bit, Swap FIFO, log `VMMAP` & thống kê tr. 26, câu hỏi tr. 17--19 |
| Mem 4 | `sections/04_syscall.tex` | System call & phân tách User/Kernel, log `os_syscall_list`/`os_syscall`, câu hỏi tr. 9, 11 |
| Mem 5 | `sections/05_dma_coprocessor.tex` | DMA RTL Verilator, DPI-C, `SIGUSR1` bất đồng bộ & GTKWave |
| Nhóm / Mem 5 | `sections/06_integration_conclusion.tex` | Đồng bộ đa nhân, sửa lỗi tích hợp, câu hỏi tr. 25, kết luận |

## 3. Lưu ý trước khi mở PR

1. Điền đầy đủ **Họ tên và MSSV** ở trang bìa trong `report.tex` (dòng `\stuname{...}`).
2. Bên trong khối `\begin{lstlisting}...\end{lstlisting}` **chỉ dùng ký tự ASCII không dấu** để tránh lỗi gói `listings` với UTF-8.
3. Trong văn bản và `\texttt{...}`, nhớ escape ký tự gạch dưới `_` thành `\_` (ví dụ `mm\_struct`).
4. Biên dịch sạch bằng `pdflatex` 2 lần (`0` lỗi) trước khi push.
