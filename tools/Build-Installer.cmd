@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "build.bat" (
  echo Run this command from the extracted HearKey-1 ZIP.
  goto failed
)
if exist "HearKey-1.html" (
  echo Move the existing HearKey-1.html out of this folder before rebuilding.
  goto failed
)
if not defined FM1_PI32_TOOLCHAIN set "FM1_PI32_TOOLCHAIN=C:\JL\pi32"
if not exist "%FM1_PI32_TOOLCHAIN%\bin\clang.exe" (
  echo Install JieLi 2.5.3 in C:\JL or set FM1_PI32_TOOLCHAIN to the pi32 folder.
  goto failed
)
set "FM1_SOURCE_URL=https://kitao.dev/hearkey-1/source.zip"
call build.bat --package
if errorlevel 1 goto failed
copy /y "build\official-web\FM1-Official-Open-Source.html" "HearKey-1.html" >nul
if errorlevel 1 goto failed
echo Build complete. Open HearKey-1.html in Chrome or Edge.
pause
exit /b 0

:failed
echo Build failed. Do not use an earlier installer.
pause
exit /b 1
