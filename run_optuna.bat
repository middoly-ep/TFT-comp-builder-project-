@echo off
echo Kich hoat 10 luong Optuna...

for /L %%i in (1, 1, 10) do (
    start cmd /k "python Uses_Optuna.py"
    timeout /t 1 /nobreak >nul
)

echo Da mo xong 10 terminal!