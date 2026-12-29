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
set "LIBS=build\guide-controls.obj build\fixture-web.obj build\transport.obj user32.lib gdi32.lib shell32.lib iphlpapi.lib advapi32.lib ntdll.lib ole32.lib uuid.lib gdiplus.lib %WV%\x64\WebView2LoaderStatic.lib shlwapi.lib pdh.lib dwmapi.lib comdlg32.lib"
rem Optional after build.cmd qa. No production binary links either hook.
if not exist build\ui-test.exe exit /b 1
if not exist build\fixture-web.obj exit /b 1
cl %FLAGS% /DPULSE_UI_FIXTURE /c tests\air-app-guide.cpp /Fo:build\guide-controls.obj || exit /b 1
cl %FLAGS% tests\air-app-guide.cpp build\app.res /Fo:build\guide-test.obj /Fe:build\guide-test.exe /link /MANIFEST:EMBED /MANIFESTINPUT:src\ui-manifest.xml /SUBSYSTEM:CONSOLE %LIBS% || exit /b 1
build\guide-test.exe || exit /b 1
exit /b 0
