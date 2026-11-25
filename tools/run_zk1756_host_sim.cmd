@echo off
chcp 65001 >nul
set "PYTHONUTF8=1"
if exist "D:\msys64\ucrt64\bin" set "PATH=D:\msys64\ucrt64\bin;%PATH%"
python "%~dp0tests\zk1756_host\host_gui.py" --auto-start %*
