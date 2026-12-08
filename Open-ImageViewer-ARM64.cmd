
@echo off

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Could not find Visual Studio Installer.
    pause
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.ARM64 -property installationPath`) do set "VSINSTALL=%%i"

if not defined VSINSTALL (
    echo Could not find a Visual Studio installation with ARM64 C++ tools.
    pause
    exit /b 1
)

call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=arm64 -host_arch=arm64

if errorlevel 1 (
    echo Failed to initialize ARM64 MSVC environment.
    pause
    exit /b 1
)

code --new-window "%~dp0"
