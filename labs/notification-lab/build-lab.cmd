@echo off
setlocal
cd /d "%~dp0..\.."
if defined VSCMD_VER goto compile
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" exit /b 1
for /f "usebackq tokens=*" %%i in (`"%FINDER%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
:compile
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules;%ProgramFiles%\WindowsPowerShell\Modules;%PSModulePath%"
rem Test-only, never register, sign, run or install the notification reader.
set "LAB=labs\notification-lab"
set "OUT=build\notification-lab"
if not exist "%OUT%" mkdir "%OUT%"
set "FLAGS=/nologo /utf-8 /std:c++20 /EHsc /W4 /O2 /MT /bigobj /permissive- /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN"
cl %FLAGS% %LAB%\notice-test.cpp /Fo:%OUT%\notice-test.obj /Fe:%OUT%\notice-test.exe || exit /b 1
%OUT%\notice-test.exe || exit /b 1
cl %FLAGS% /DWINAPI_FAMILY=WINAPI_FAMILY_APP /await:strict %LAB%\notice.cpp /Fo:%OUT%\notice.obj /Fe:%OUT%\NoticeLab.exe /link /APPCONTAINER /SUBSYSTEM:WINDOWS WindowsApp.lib || exit /b 1
powershell.exe -NoProfile -File "%LAB%\package.ps1" || exit /b 1
