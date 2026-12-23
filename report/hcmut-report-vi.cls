\NeedsTeXFormat{LaTeX2e}
\ProvidesClass{hcmut-report-vi}[2025/01/01 CO3009 report class]

% ==========================================
% PASS OPTIONS -> article
% ==========================================
\DeclareOption*{\PassOptionsToClass{\CurrentOption}{article}}
\ProcessOptions\relax
\LoadClass[12pt,a4paper]{article}

% ==========================================
% PACKAGES
% ==========================================
\RequirePackage{anyfontsize,amsmath,amssymb}
\RequirePackage{geometry,graphicx,indentfirst,setspace}
\RequirePackage{booktabs}

% Caption setup
\RequirePackage{caption}
\captionsetup{justification=centering}

\RequirePackage{fancyhdr,hyperref}
\RequirePackage[super,square,sort]{natbib}

% ==========================================
% LANGUAGE & FONTS (pdfLaTeX + XeLaTeX/LuaLaTeX)
% ==========================================
\RequirePackage{iftex}

\ifPDFTeX
    % BẮT BUỘC cho pdfLaTeX để đọc file UTF8 và xử lý tiếng Việt đúng dấu
    \RequirePackage[utf8]{inputenc}
    \RequirePackage[T5]{fontenc}
    \RequirePackage{textcomp} % Hỗ trợ thêm ký tự
\else
    % XeLaTeX / LuaLaTeX dùng fontspec (Unicode trực tiếp, không dùng T5)
    \RequirePackage{fontspec}
\fi


\AtBeginDocument{
 \renewcommand{\figurename}{Hình}
 \renewcommand{\tablename}{Bảng}
 \renewcommand{\lstlistingname}{Đoạn mã}
}
% Gói listings và màu
\RequirePackage{listings}
\RequirePackage{xcolor}

% =Gói fontspec và setmonofont đã bị XÓA vì chỉ dành cho LuaLaTeX=

% ==========================================
% LOGO DEFINITIONS
% ==========================================
\newcommand{\HCMUTlogoSmall}{\includegraphics[width=20pt]{graphics/hcmut.png}}
\newcommand{\HCMUTlogoBig}{\includegraphics[scale=0.4]{graphics/hcmut.png}}

% ==========================================
% USER FIELDS
% ==========================================

%%% Vietnames names %%%
\newcommand{\@upperuniname}{Đại học quốc gia Thành phố Hồ Chí Minh}
\newcommand{\@uniname}{Trường Đại học Bách Khoa Thành phố Hồ Chí Minh}
\newcommand{\@deptname}{Khoa Khoa học và Kỹ thuật Máy tính}
\newcommand{\deptname}[1]{\renewcommand{\@deptname}{#1}}

\newcommand{\@coursename}{Course name}
\newcommand{\coursename}[1]{\renewcommand{\@coursename}{#1}}

\newcommand{\@reporttype}{Assignment Report}
\newcommand{\reporttype}[1]{\renewcommand{\@reporttype}{#1}}

\renewcommand{\@title}{Report title}

\newcommand{\@advisor}{ADVISOR}
\newcommand{\advisor}[1]{\renewcommand{\@advisor}{#1}}

\newcommand{\@stuname}{STUDENT: H (xxxxxxx)}
\newcommand{\stuname}[1]{\renewcommand{\@stuname}{#1}}

\newcommand{\@reportplace}{Hồ Chí Minh}
\newcommand{\reportplace}[1]{\renewcommand{\@reportplace}{#1}}
% LAYOUT SETUP
% ==========================================
\geometry{
    paper=a4paper,
    left=3cm,
    right=2cm,
    vmargin=2cm,
    includeheadfoot=true,
    headheight=38pt
}

\onehalfspacing
\raggedbottom
\sloppy
\hbadness=10000
\vbadness=10000
\renewcommand{\arraystretch}{1.2}
\let\origunderscore\_
\renewcommand{\_}{\origunderscore\allowbreak}

\setcounter{secnumdepth}{3}
\setcounter{tocdepth}{3}

\AtBeginDocument{\counterwithin{equation}{section}}
\AtBeginDocument{\counterwithin{table}{section}}
\AtBeginDocument{\counterwithin{figure}{section}}
\AddToHook{begindocument/end}{\counterwithin{lstlisting}{section}}

% ==========================================
% HYPERREF SETUP
% ==========================================
\hypersetup{
    colorlinks=true,
    linkcolor=black,
    citecolor=red,
    urlcolor=blue
}

% ==========================================

\lstset{basicstyle=\ttfamily\footnotesize,columns=fullflexible,breaklines=true,
showstringspaces=false,keepspaces=true}
% HEADER & FOOTER (Hỗ trợ Twoside/Oneside)
% =Sửa lỗi lặp code=
% ==========================================
\pagestyle{fancy}
\fancyhf{} % Xóa sạch header/footer cũ
\renewcommand{\headrulewidth}{0.3pt}
\renewcommand{\footrulewidth}{0pt}

% Định nghĩa khối nội dung Header (để đỡ phải viết lại 2 lần)
% Định nghĩa nội dung cho trang LẺ (Odd) - Logo bên phải (giống code cũ của bạn)
\newcommand{\@HeaderContentOdd}{
    \begin{tabular}{rl}
        \begin{tabular}{l}
            \ttfamily\@uniname \\[2pt]
            \hspace{6.5em}\ttfamily\@deptname
        \end{tabular}
         & \HCMUTlogoSmall
    \end{tabular}
}

% Định nghĩa nội dung cho trang CHẴN (Even) - Logo bên trái (phiên bản "lật")
\newcommand{\@HeaderContentEven}{
    \begin{tabular}{lr} % <-- Đổi thành 'lr'
        \HCMUTlogoSmall & % <-- Logo đứng trước
        \begin{tabular}{l}
            \ttfamily\@uniname \\[2pt]
            \ttfamily\@deptname % <-- Text đứng sau, bỏ hspace vì đã căn lề trái
        \end{tabular}
    \end{tabular}
}

% Kiểm tra chế độ in (Twoside hay Oneside)
\if@twoside
    % --- TRƯỜNG HỢP TWOSIDE (In 2 mặt) ---
    % RO = Right Odd (Phải trang lẻ) -> Dùng nội dung Lẻ
    % LE = Left Even (Trái trang chẵn) -> Dùng nội dung Chẵn
    \fancyhead[RO]{\@HeaderContentOdd}
    \fancyhead[LE]{\@HeaderContentEven}
\else
    % --- TRƯỜNG HỢP ONESIDE (Mặc định) ---
    % Luôn nằm bên phải -> Dùng nội dung Lẻ
    \fancyhead[R]{\@HeaderContentOdd}
\fi

% Số trang luôn nằm giữa
\fancyfoot[C]{\thepage}

% ==========================================
% COVER PAGE COMMAND
% ==========================================
\newcommand{\coverpage}{
    \hypersetup{pageanchor=false}
    \pagestyle{empty}
    \vspace*{-3\baselineskip}
    \begin{center}
        \MakeUppercase{\@upperuniname}\\
        \MakeUppercase{\@uniname}\\
        \MakeUppercase{\@deptname}

        \vfill \HCMUTlogoBig \vfill

        \bfseries
        \begin{tabular}{c}
            \Large\@coursename                                 \\[4pt] \midrule \\[4pt]
            \Large\@reporttype                                 \\[8pt]
            \Huge\parbox[c]{0.8\linewidth}{\centering \@title} \\[6pt] \bottomrule
        \end{tabular}

        \vfill
        \mdseries
        \begin{tabular}{rl}
            \textbf{GVHD} & \@advisor \\
            \textbf{Lớp} & \coursegroup \\
            \textbf{Học kỳ} & 261 -- Năm học 2026--2027
        \end{tabular}\par\medskip
        \@stuname\par\medskip
        \textbf{GitHub}\quad\small\projectrepo\par
        \vfill
        \normalsize
        \MakeUppercase{\@reportplace, tháng 12 năm 2026}
    \end{center}
    \clearpage
    \hypersetup{pageanchor=true}
    \pagestyle{fancy}
}

% ==========================================
% LIST COMMANDS (SỬA LỖI TOC/BABEL)
% ==========================================
\makeatletter

% Tên danh sách tiếng Việt
\AtBeginDocument{
    \renewcommand{\listfigurename}{Danh sách hình vẽ}
    \renewcommand{\listtablename}{Danh sách bảng}
    \renewcommand{\lstlistlistingname}{Danh sách đoạn mã}
    \renewcommand{\contentsname}{Mục lục}
}

% 2. Định nghĩa lại lệnh in danh sách
% Thêm vào mục lục để khối đầu tài liệu được liệt kê đầy đủ
\renewcommand{\listoffigures}{%
    \clearpage
    \phantomsection
    \addcontentsline{toc}{section}{\listfigurename}
    \section*{\listfigurename}
    \@starttoc{lof}
}

\renewcommand{\listoftables}{%
    \clearpage
    \phantomsection
    \addcontentsline{toc}{section}{\listtablename}
    \section*{\listtablename}
    \@starttoc{lot}
}

\renewcommand{\lstlistoflistings}{%
    \clearpage
    \phantomsection
    \addcontentsline{toc}{section}{\lstlistlistingname}
    \section*{\lstlistlistingname}
    \@starttoc{lol}
}

% 3. Sửa lệnh TOC (Giữ nguyên)
\renewcommand{\tableofcontents}{%
    % \cleardoublepage
    \phantomsection
    \addcontentsline{toc}{section}{\contentsname}
    \section*{\contentsname}
    \@starttoc{toc}
}

\makeatother
