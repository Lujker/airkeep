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
set "LIBS=build\desktop-actions.obj build\interactive.obj build\transport.obj user32.lib gdi32.lib shell32.lib iphlpapi.lib advapi32.lib ntdll.lib ole32.lib uuid.lib gdiplus.lib %WV%\x64\WebView2LoaderStatic.lib shlwapi.lib pdh.lib dwmapi.lib comdlg32.lib"
rem Run after build.cmd qa. No rustup or installed SDK changes.
if not exist build\airkeep mkdir build\airkeep
set "OUT=build\airkeep"
if /i "%~1"=="air1" goto retained
if /i "%~1"=="geometry" goto retained
if "%~1"=="link" goto relink
if not defined RUSTC set "RUSTC=%OUT%\toolchain\bin\rustc.exe"
"%RUSTC%" --edition 2021 --crate-type staticlib -C opt-level=3 -C panic=abort -C target-feature=+crt-static tests\air-rank.rs -o %OUT%\rust.lib || exit /b 1
cl %FLAGS% /c tests\air-rank.cpp /Fo:%OUT%\cpp.obj || exit /b 1
cl %FLAGS% /DAIR_COST /c tests\widget.cpp /Fo:%OUT%\cost.obj || exit /b 1
:relink
rem Never compare the candidate against itself. The UI baseline is pinned in tests/upgrade.js.
node tests\upgrade.js --prepare || exit /b 1
>%OUT%\base.rc echo 101 RCDATA "build/upgrade/preview/dashboard.html"
>>%OUT%\base.rc echo 108 RCDATA "build/xterm/package/css/xterm.css"
>>%OUT%\base.rc echo 111 RCDATA "build/upgrade/preview/studio.js"
>>%OUT%\base.rc echo 112 RCDATA "build/upgrade/preview/inbox.js"
>>%OUT%\base.rc echo 114 RCDATA "build/upgrade/preview/lookup.js"
rc /nologo /fo %OUT%\base.res %OUT%\base.rc || exit /b 1
link /nologo /out:%OUT%\cpp.exe /subsystem:console %OUT%\cpp.obj %OUT%\cost.obj %OUT%\base.res %LIBS% || exit /b 1
link /nologo /out:%OUT%\rust.exe /subsystem:console %OUT%\rust.lib %OUT%\cost.obj %OUT%\base.res %LIBS% || exit /b 1
link /nologo /out:%OUT%\candidate.exe /subsystem:console %OUT%\cpp.obj %OUT%\cost.obj build\app.res %LIBS% || exit /b 1
exit /b 0

:retained
rem The old host was built on its own source revision. Do not overwrite it.
set "OUT=build\airkeep\series"
if not exist "%OUT%" mkdir "%OUT%"
if /i "%~1"=="air1" if not exist "%OUT%\preview1.exe" (
    echo Put the trusted preview.1 test fixture in %OUT%\preview1.exe first.
    exit /b 1
)
cl %FLAGS% /c tests\air-rank.cpp /Fo:%OUT%\cpp.obj || exit /b 1
cl %FLAGS% /DAIR_COST /c tests\widget.cpp /Fo:%OUT%\cost.obj || exit /b 1
rc /nologo /fo %OUT%\cost.res src\app.rc || exit /b 1
link /nologo /out:%OUT%\measure.exe /manifest:embed /manifestinput:src\ui-manifest.xml /subsystem:console %OUT%\cpp.obj %OUT%\cost.obj %OUT%\cost.res %LIBS% || exit /b 1
