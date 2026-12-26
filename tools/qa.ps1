# Run in a standard Windows desktop session. No install or service changes.
[CmdletBinding()]
param([switch]$Built)
$ErrorActionPreference = 'Stop'
if ([Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
        [Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'Use an ordinary, non-elevated terminal for the user-session tests.'
}
$oldValidation = $env:PULSE_VALIDATE
$oldModules = $env:NODE_PATH
$oldPort = $env:PULSE_HTTP_PORT
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $env:PULSE_VALIDATE = '1'
    $env:PULSE_HTTP_PORT = $null
    if (Test-Path -LiteralPath 'build/ui-deps/node_modules/playwright-core/package.json') {
        $env:NODE_PATH = (Join-Path $PWD 'build/ui-deps/node_modules') + [IO.Path]::PathSeparator + $oldModules
    }
    node -e "require('playwright-core')"
    if ($LASTEXITCODE) { throw 'Make playwright-core available first. See docs/guides/testing.md.' }
    if (!$Built) {
        .\build.cmd qa
        if ($LASTEXITCODE) { throw 'The Windows QA build failed.' }
    }
    foreach ($file in 'WslPulse.exe','widget.exe','ui-test.exe','view-test.exe','pipes.exe') {
        if (!(Test-Path -LiteralPath "build/$file")) { throw "Missing $file. Run build.cmd qa first." }
    }
    foreach ($flag in '--packaged-test','--peek-test','--hover-test','--migration-test','--stop-test','--efficiency-test','--idle-test') {
        Write-Output "Running widget $flag"
        .\build\widget.exe $flag
        if ($LASTEXITCODE) { throw "widget $flag failed" }
    }
    .\build\pipes.exe
    if ($LASTEXITCODE) { throw 'Output capture and cancellation test failed' }
    .\build\ui-test.exe
    if ($LASTEXITCODE) { throw 'Windows UI Automation test failed' }
    foreach ($suite in 'dashboard','board','studio','systems','workspace','stop','agent','automation','compatibility','parity','transport','interactive','efficiency','monitor','processes','chronicle','inbox','inbox-load','peek','shell','letterbox','windows-notices','diagnostics','portable','heap','site','navigation','catalog') {
        Write-Output "Running tests/$suite.js"
        node "tests/$suite.js"
        if ($LASTEXITCODE) { throw "$suite failed" }
    }
    Write-Output 'All Windows automation and regression tests passed.'
} finally {
    $env:PULSE_VALIDATE = $oldValidation
    $env:NODE_PATH = $oldModules
    $env:PULSE_HTTP_PORT = $oldPort
    Pop-Location
}
