# Offline browser fixtures and the isolated MCP mail test. Never install Pulse.
[CmdletBinding()]
param([switch]$Measure, [switch]$BrowserOnly)
$ErrorActionPreference = 'Stop'
if ([Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
        [Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'Use an ordinary Windows account.'
}
$oldModules = $env:NODE_PATH
$oldValidation = $env:PULSE_VALIDATE
$oldReport = $env:PULSE_REPORT
$oldWidget = $env:PULSE_WIDGET
Push-Location (Join-Path $PSScriptRoot '..')
try {
    if (Test-Path -LiteralPath 'build/ui-deps/node_modules/playwright-core/package.json') {
        $env:NODE_PATH = (Join-Path $PWD 'build/ui-deps/node_modules') + [IO.Path]::PathSeparator + $oldModules
    }
    $env:PULSE_VALIDATE = '1'
    $env:PULSE_REPORT = 'build/desktop-qa'
    $env:PULSE_WIDGET = 'build/widget.exe'
    New-Item -ItemType Directory -Force -Path $env:PULSE_REPORT | Out-Null
    if (!$BrowserOnly -and !(Test-Path -LiteralPath 'build/widget.exe')) {
        throw 'Use build.cmd qa first, or select -BrowserOnly to skip the isolated MCP exchange.'
    }
    $suites = @('windows','geometry','lifetime','lab','lookup','sources','builder','modes','focus','recovery','access','screens','census')
    if (!$BrowserOnly) { $suites += 'agents' }
    if ($Measure) { $suites += 'cost' }
    foreach ($suite in $suites) {
        Write-Output "Running desktop-$suite"
        node "tests/desktop-$suite.js"
        if ($LASTEXITCODE) { throw "Desktop suite failed: $suite" }
    }
    Write-Output "Passed $($suites.Count) Desktop lab suites."
} finally {
    $env:PULSE_VALIDATE = $oldValidation
    $env:NODE_PATH = $oldModules
    $env:PULSE_REPORT = $oldReport
    $env:PULSE_WIDGET = $oldWidget
    Pop-Location
}
