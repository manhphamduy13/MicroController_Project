@echo off
setlocal
pushd "%~dp0" || exit /b 1
for /L %%i in (1,1,3) do (
  xelatex -interaction=nonstopmode -halt-on-error report.tex || (popd & exit /b 1)
)
popd
echo OK: report.pdf
