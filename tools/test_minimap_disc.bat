@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0.."
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "NAV_TEST_VS=%%I"
if not defined NAV_TEST_VS exit /b 1
call "%NAV_TEST_VS%\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul
if errorlevel 1 exit /b 1
set "NAV_TEST_DIR=%TEMP%\skeeto-minimap-%RANDOM%-%RANDOM%"
mkdir "%NAV_TEST_DIR%" || exit /b 1
cl /nologo /EHsc /std:c++17 /utf-8 /W3 /WX /I"src\skeeto\core" /Fe"%NAV_TEST_DIR%\test_minimap_disc.exe" /Fo"%NAV_TEST_DIR%\\" tools\test_minimap_disc.cpp src\skeeto\core\shared\skeeto_ui_text.cpp
if not errorlevel 1 "%NAV_TEST_DIR%\test_minimap_disc.exe"
set "NAV_TEST_RESULT=%errorlevel%"
if exist "%NAV_TEST_DIR%\test_minimap_disc.obj" del "%NAV_TEST_DIR%\test_minimap_disc.obj"
if exist "%NAV_TEST_DIR%\skeeto_ui_text.obj" del "%NAV_TEST_DIR%\skeeto_ui_text.obj"
if exist "%NAV_TEST_DIR%\test_minimap_disc.exe" del "%NAV_TEST_DIR%\test_minimap_disc.exe"
rmdir "%NAV_TEST_DIR%"
exit /b %NAV_TEST_RESULT%
