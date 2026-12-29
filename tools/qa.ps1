# Run in a standard Windows desktop session. No install or service changes.
[CmdletBinding()]
param([switch]$Built, [switch]$AllowLockedFixture)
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
    python -IB tests/air-release.py
    if ($LASTEXITCODE) { throw 'Documentation or gallery preflight failed' }
    node tests/air-practice.js --verify
    if ($LASTEXITCODE) { throw 'Recheck the demo against the isolated MCP fixture' }
    node tests/air-practice-ui.js
    if ($LASTEXITCODE) { throw 'Offline lesson UI failed' }
    foreach ($flag in '--packaged-test','--peek-test','--hover-test','--migration-test','--test-personal','--stop-test','--efficiency-test','--air-cycle-test','--idle-test') {
        Write-Output "Running widget $flag"
        .\build\widget.exe $flag
        if ($LASTEXITCODE) { throw "widget $flag failed" }
    }
    .\build\pipes.exe
    if ($LASTEXITCODE) { throw 'Output capture and cancellation test failed' }
    if ($AllowLockedFixture) { .\build\ui-test.exe --allow-locked-fixture }
    else { .\build\ui-test.exe }
    if ($LASTEXITCODE) { throw 'Windows UI Automation test failed' }
    .\tests\air-tabs.cmd
    if ($LASTEXITCODE) { throw 'Airkeep window navigation test failed' }
    .\tests\air-native.cmd
    if ($LASTEXITCODE) { throw 'Native Airkeep fixtures failed' }
    foreach ($suite in 'air-library','air-theme','air-access','air-motion','air-travel','air-entry','air-home','air-close','air-processes','air-traces','air-retained','air-pacing','air-observations','air-time','air-clean','air-housekeeping','air-space','air-disks','air-demo','air-start','air-bindings','air-guides','air-toolbox','air-inbox','air-support','air-channels','air-watch','air-forecast','air-debugger','air-working','air-islands','air-lifecycle','air-sandbox','air-sandbox-ui','dashboard','board','studio','systems','workspace','stop','agent','automation','compatibility','parity','transport','air-site','air-parameters','air-director','air-study','air-journey','air-skill','interactive','efficiency','monitor','processes','chronicle','inbox','inbox-load','peek','shell','letterbox','windows-notices','diagnostics','portable','heap','site','navigation','catalog') {
        Write-Output "Running tests/$suite.js"
        node "tests/$suite.js"
        if ($LASTEXITCODE) { throw "$suite failed" }
    }
    if ($AllowLockedFixture) { Write-Output 'Fixture suite passed. Check PENDING lines for physical desktop coverage.' }
    else { Write-Output 'All Windows automation and regression tests passed.' }
} finally {
    $env:PULSE_VALIDATE = $oldValidation
    $env:NODE_PATH = $oldModules
    $env:PULSE_HTTP_PORT = $oldPort
    Pop-Location
}
