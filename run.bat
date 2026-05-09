@echo off
echo --- Dang Build Game... ---
D:/Code/Enviroment/MYSY22/ucrt64/bin/g++.exe -fdiagnostics-color=always -g main.cpp -o main.exe -I D:/SFML/include -L D:/SFML/lib -lsfml-graphics -lsfml-window -lsfml-system

if %errorlevel% neq 0 (
    echo 🔴 Build error
    pause
    exit /b
)

echo 🟢 Build XONG! Dang mo Game...
.\main.exe