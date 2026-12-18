@echo off
setlocal
cd /d "%~dp0\.."
echo =============================================
echo THOR - Strong Tones Academy VST3 Build
 echo Target: Windows 10 x64 / Cubase 16
 echo =============================================
where cmake >nul 2>nul || (echo ERROR: CMake 3.22+ not found.& pause & exit /b 1)
where git >nul 2>nul || (echo ERROR: Git not found. Install Git for Windows.& pause & exit /b 1)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (echo CMake configure failed.& pause & exit /b 1)
cmake --build build --config Release --target THOR_VST3
if errorlevel 1 (echo Build failed.& pause & exit /b 1)
echo.
echo Build finished. Look in build\THOR_artefacts\Release\VST3\
echo Copy THOR.vst3 to C:\Program Files\Common Files\VST3\
pause
