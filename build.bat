@echo off
rem Builds the program and opens the window.
cd /d "%~dp0"
where g++ >nul 2>nul || (
  echo g++ was not found. Install MSYS2 and add D:\msys64\ucrt64\bin to PATH, then restart VS Code.
  pause
  exit /b 1
)
echo Building... the first build takes about a minute.
g++ -std=c++17 -O2 -municode -mwindows -Iimgui -Iimgui/backends App/main.cpp App/Gui.cpp App/Hospital.cpp imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp imgui/backends/imgui_impl_win32.cpp imgui/backends/imgui_impl_dx11.cpp -o HospitalQueue.exe -ld3d11 -ld3dcompiler -ldxgi -ldwmapi -lgdi32 -static
if errorlevel 1 (
  echo Build failed. Copy the first error above and send it.
  pause
  exit /b 1
)
echo Done. Opening the window.
start "" HospitalQueue.exe
