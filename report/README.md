# Báo cáo CO3009 · TN01 · HK261

Mở [report.pdf](report.pdf) để xem bản đã biên dịch. Tệp chính là [report.tex](report.tex). Giữ nguyên các thư mục `sections/`, `graphics/` cùng lớp `hcmut-report-vi.cls` và gói `codespace.sty`.

## Biên dịch

Dùng TeX Live có XeLaTeX, font Latin Modern, TikZ, listings, mdframed, lstautogobble, adjustbox, natbib và cleveref. Trên Windows, từ thư mục gốc của repository chạy trong PowerShell

```powershell
.\report\build.cmd
```

Trên hệ khác, chạy trong thư mục report

```bash
xelatex -interaction=nonstopmode -halt-on-error report.tex
xelatex -interaction=nonstopmode -halt-on-error report.tex
xelatex -interaction=nonstopmode -halt-on-error report.tex
```

Ba lượt cập nhật mục lục, danh sách bảng, hình và tham chiếu. Trong VS Code có LaTeX Workshop, mở trực tiếp thư mục report để dùng cấu hình XeLaTeX đi kèm.
