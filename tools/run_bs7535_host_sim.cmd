@echo off
chcp 65001 >nul
set "PYTHONUTF8=1"
if exist "D:\msys64\ucrt64\bin" set "PATH=D:\msys64\ucrt64\bin;%PATH%"
python "%~dp0tests\bs7535_host\host_gui.py" --auto-start %*
