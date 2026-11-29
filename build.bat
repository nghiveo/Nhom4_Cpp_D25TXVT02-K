@echo off
rem ======================================================================
rem  Build vocab_app.exe with MinGW-w64 g++ (MSYS2 UCRT64), C++17
rem  Bien dich: chay "build.bat" trong thu muc du an (can g++ trong PATH)
rem ======================================================================
chcp 65001 >nul
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
    echo [!] Không tìm thấy g++ trong PATH / g++ was not found in PATH.
    echo     Cài MSYS2 rồi thêm C:\msys64\ucrt64\bin vào PATH / Install MSYS2 and add C:\msys64\ucrt64\bin to PATH.
    exit /b 1
)

echo [*] Đang biên dịch / Compiling...
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude ^
    src\main.cpp src\Word.cpp src\DictionaryManager.cpp src\StorageHandler.cpp ^
    src\QuizSession.cpp src\AnalyticsDashboard.cpp src\ConsoleUI.cpp ^
    src\ConsoleEncoding.cpp src\MenuRenderer.cpp src\JsonValue.cpp ^
    src\HttpClient.cpp src\GeminiClient.cpp src\GeminiWordStore.cpp ^
    src\ConsoleInput.cpp src\GeminiConsoleUI.cpp ^
    -o vocab_app.exe -lwinhttp -static -s
if errorlevel 1 (
    echo [!] Biên dịch thất bại / Build failed.
    exit /b 1
)
echo [v] Đã tạo / Built vocab_app.exe - chạy / run: vocab_app.exe
