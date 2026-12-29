@echo off
setlocal
cd /d "%~dp0.."
if defined VSCMD_VER goto compile
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" exit /b 1
for /f "usebackq tokens=*" %%i in (`"%FINDER%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
:compile
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules;%ProgramFiles%\WindowsPowerShell\Modules;%PSModulePath%"
set "WV=build\webview-1.0.3719.77\build\native"
set "FLAGS=/nologo /std:c++20 /utf-8 /EHsc /Od /MT /W4 /permissive- /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN"
set "FLAGS=%FLAGS% /bigobj /Ibuild /I%WV%\include"
set "NET=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319"
set "WPF=%NET%\WPF"
"%NET%\csc.exe" /nologo /utf8output /target:exe /platform:x64 /out:build\AirTabPeer.exe /r:"%NET%\System.Xaml.dll" /r:"%WPF%\WindowsBase.dll" /r:"%WPF%\PresentationFramework.dll" /r:"%WPF%\PresentationCore.dll" tests\AirTabPeer.cs || exit /b 1
cl %FLAGS% tests\air-tabs.cpp /Fo:build\air-tabs.obj /Fe:build\air-tabs.exe /link /SUBSYSTEM:CONSOLE gdi32.lib user32.lib shell32.lib advapi32.lib ole32.lib uuid.lib dwmapi.lib || exit /b 1
build\air-tabs.exe || exit /b 1
exit /b 0
