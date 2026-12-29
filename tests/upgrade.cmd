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
rem Run after build.cmd qa. Sources are pinned and read only from local git.
node tests\upgrade.js --prepare || exit /b 1
set "FLAGS=%FLAGS% /bigobj /Ibuild /I%WV%\include"
set "LIBS=user32.lib gdi32.lib shell32.lib iphlpapi.lib advapi32.lib ntdll.lib ole32.lib uuid.lib gdiplus.lib %WV%\x64\WebView2LoaderStatic.lib shlwapi.lib pdh.lib dwmapi.lib comdlg32.lib"
set "ACTIONS=build\desktop-actions.obj build\interactive.obj build\transport.obj"
if /i "%~1"=="reference" goto reference
cl %FLAGS% /Ibuild\upgrade\stable tests\upgrade.cpp /Fo:build\upgrade\stable.obj /Fe:build\upgrade\stable.exe /link /SUBSYSTEM:CONSOLE %LIBS% || exit /b 1
cl %FLAGS% /Ibuild\upgrade\first tests\upgrade.cpp /Fo:build\upgrade\first.obj /Fe:build\upgrade\first.exe /link /SUBSYSTEM:CONSOLE %ACTIONS% %LIBS% || exit /b 1
cl %FLAGS% /DAIR_RECENT /Ibuild\upgrade\preview tests\upgrade.cpp /Fo:build\upgrade\preview.obj /Fe:build\upgrade\preview.exe /link /SUBSYSTEM:CONSOLE %ACTIONS% %LIBS% || exit /b 1
rem Pin the last release and compile its own action objects. Its Action layout predates per-run inputs.
for %%A in (desktop_actions interactive transport) do (
    cl %FLAGS% /c build\upgrade\air14\%%A.cpp /Fo:build\upgrade\air14-%%A.obj || exit /b 1
)
cl %FLAGS% /DAIR_RECENT /DAIR_SETUP_COPY /Ibuild\upgrade\air14 tests\upgrade.cpp /Fo:build\upgrade\air14.obj /Fe:build\upgrade\air14.exe /link /SUBSYSTEM:CONSOLE build\upgrade\air14-desktop_actions.obj build\upgrade\air14-interactive.obj build\upgrade\air14-transport.obj %LIBS% || exit /b 1
cl %FLAGS% /DAIR_RECENT /DAIR_SETUP_COPY /Isrc tests\upgrade.cpp /Fo:build\upgrade\next.obj /Fe:build\upgrade\next.exe /link /SUBSYSTEM:CONSOLE %ACTIONS% %LIBS% || exit /b 1
node tests\upgrade.js || exit /b 1
exit /b 0
:reference
rem Relink the optimized test host with the earlier dashboard, studio and shared CSS.
rem This code path deliberately does not compile a second, different C++ fixture.
if not exist build\widget.obj exit /b 1
>build\upgrade\reference.rc echo 101 RCDATA "build/upgrade/first/dashboard.html"
>>build\upgrade\reference.rc echo 111 RCDATA "build/upgrade/first/studio.js"
>>build\upgrade\reference.rc echo 108 RCDATA "build/xterm/package/css/xterm.css"
rc /nologo /fo build\upgrade\reference.res build\upgrade\reference.rc || exit /b 1
link /nologo /out:build\pace-reference.exe /subsystem:console build\widget.obj build\upgrade\reference.res %ACTIONS% %LIBS% || exit /b 1
exit /b 0
