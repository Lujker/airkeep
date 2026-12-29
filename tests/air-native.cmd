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
set "FLAGS=/nologo /std:c++20 /utf-8 /EHsc /O2 /MT /W4 /permissive- /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN"
set "FLAGS=%FLAGS% /bigobj /Ibuild /I%WV%\include"
if not exist build\airkeep mkdir build\airkeep
set "OUT=build\airkeep"
cl %FLAGS% tests\air-inputs.cpp /Fo:%OUT%\inputs-test.obj /Fe:%OUT%\inputs-test.exe || exit /b 1
%OUT%\inputs-test.exe || exit /b 1
cl %FLAGS% tests\air-wire.cpp /Fo:%OUT%\wire-test.obj /Fe:%OUT%\wire-test.exe || exit /b 1
%OUT%\wire-test.exe || exit /b 1
cl %FLAGS% tests\air-start.cpp /Fo:%OUT%\test-start.obj /Fe:%OUT%\test-start.exe advapi32.lib || exit /b 1
%OUT%\test-start.exe || exit /b 1
cl %FLAGS% tests\air-files.cpp /Fo:%OUT%\files-test.obj /Fe:%OUT%\files-test.exe advapi32.lib shell32.lib ole32.lib uuid.lib psapi.lib user32.lib || exit /b 1
%OUT%\files-test.exe || exit /b 1
cl %FLAGS% tests\air-trial.cpp /Fo:%OUT%\trial-test.obj /Fe:%OUT%\trial-test.exe shell32.lib || exit /b 1
%OUT%\trial-test.exe || exit /b 1
cl %FLAGS% tests\air-leaders.cpp /Fo:%OUT%\leaders-test.obj /Fe:%OUT%\leaders-test.exe iphlpapi.lib ntdll.lib || exit /b 1
%OUT%\leaders-test.exe || exit /b 1
cl %FLAGS% tests\air-trends.cpp /Fo:%OUT%\trends-test.obj /Fe:%OUT%\trends-test.exe iphlpapi.lib ntdll.lib || exit /b 1
%OUT%\trends-test.exe || exit /b 1
cl %FLAGS% tests\air-counters.cpp /Fo:%OUT%\counter-test.obj /Fe:%OUT%\counter-test.exe iphlpapi.lib ntdll.lib advapi32.lib pdh.lib psapi.lib || exit /b 1
%OUT%\counter-test.exe || exit /b 1
exit /b 0
