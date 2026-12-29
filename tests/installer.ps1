# Run only on a fresh hosted runner. Never replace a local installation.
$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') {
    throw 'The install and removal test requires a hosted GitHub runner'
}
Set-Location "$PSScriptRoot\.."
$root = Join-Path $env:RUNNER_TEMP 'WSLPulse-Test'
if (Test-Path $root) { throw 'Test directory already exists' }
$settings = 'HKCU:\Software\WSL Pulse'
if (Test-Path $settings) { throw 'The installation test requires an empty user profile' }
$ownStartup = Join-Path ([Environment]::GetFolderPath('Startup')) 'Airkeep.lnk'
$oldStartup = Join-Path ([Environment]::GetFolderPath('Startup')) 'WSL Pulse.lnk'
$startMenu = Join-Path ([Environment]::GetFolderPath('Programs')) 'Airkeep.lnk'
$previousMenu = Join-Path ([Environment]::GetFolderPath('Programs')) 'WSL Pulse.lnk'
foreach ($link in $ownStartup,$oldStartup,$startMenu,$previousMenu) {
    if (Test-Path -LiteralPath $link) { throw 'Shortcut tests need a fresh desktop' }
}
foreach ($asset in 'Portable-x64.zip','Setup-x64.exe') {
    if ((Get-FileHash ".\build\release\Airkeep-$asset").Hash -ne (Get-FileHash ".\build\release\WSL-Pulse-$asset").Hash) {
        throw 'Update aliases differ'
    }
}
$argsSetup = '/SP- /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /DIR="' + $root + '"'
$p = Start-Process .\build\release\Airkeep-Setup-x64.exe -ArgumentList $argsSetup -WindowStyle Hidden -Wait -PassThru
if ($p.ExitCode) { throw "Setup exit $($p.ExitCode)" }
$before = (Get-FileHash .\build\WslPulse.exe).Hash
if ((Get-FileHash "$root\WslPulse.exe").Hash -ne $before) { throw 'Installed binary differs' }
if (!(Test-Path $startMenu) -or (Test-Path $ownStartup) -or (Test-Path $oldStartup)) { throw 'Wrong initial shortcuts' }
# Only here, on a fresh hosted runner, impersonate legacy shortcuts in the disposable profile.
$shell = New-Object -ComObject WScript.Shell
$legacy = $shell.CreateShortcut($oldStartup)
$legacy.TargetPath = "$root\WslPulse.exe"
$legacy.Arguments = '--login --widget'
$legacy.Save()
$approved = (Get-FileHash $oldStartup).Hash
Move-Item -LiteralPath $startMenu -Destination $previousMenu
# Reinstall over the same directory with synthetic per-user values.
$sample = @{
    'Desktop.v1' = '{"home":8,"density":1}'
    'Sequence.v1' = '[{"type":"time","delay":5}]'
    'Rules.v1' = '[{"enabled":false,"label":"fixture"}]'
    'Runtime/Fixture' = "7 15`n`n+user/example.service"
    'Environment.v1' = '{"fixture":"preserve-on-reinstall"}'
}
if (!(Test-Path $settings)) { New-Item -Path $settings | Out-Null }
foreach ($key in $sample.Keys) {
    New-ItemProperty -LiteralPath $settings -Name $key -Value $sample[$key] -PropertyType String -Force | Out-Null
}
# No /DIR on the second pass. Keep the prior directory and the startup approval key.
$argsReinstall = '/SP- /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /TASKS=login'
$again = Start-Process .\build\release\Airkeep-Setup-x64.exe -ArgumentList $argsReinstall -WindowStyle Hidden -Wait -PassThru
if ($again.ExitCode -or (Get-FileHash "$root\WslPulse.exe").Hash -ne $before) { throw 'Reinstallation failed' }
if ((Test-Path $ownStartup) -or (Get-FileHash $oldStartup).Hash -ne $approved -or
    !(Test-Path $startMenu) -or (Test-Path $previousMenu)) { throw 'Legacy identity did not round-trip' }
Remove-Item -LiteralPath $oldStartup
$signIn = Start-Process .\build\release\Airkeep-Setup-x64.exe -ArgumentList $argsReinstall -WindowStyle Hidden -Wait -PassThru
if ($signIn.ExitCode -or !(Test-Path $ownStartup) -or (Test-Path $oldStartup)) { throw 'Expected one new login link' }
$shortcut = $shell.CreateShortcut($ownStartup)
if ($shortcut.Arguments -cne '--login --widget' -or $shortcut.TargetPath -ne "$root\WslPulse.exe") { throw 'Unexpected sign-in action' }
Remove-Item -LiteralPath $ownStartup
$repeat = Start-Process .\build\release\Airkeep-Setup-x64.exe -ArgumentList $argsSetup -WindowStyle Hidden -Wait -PassThru
if ($repeat.ExitCode -or (Test-Path $ownStartup) -or (Test-Path $oldStartup)) { throw 'Unapproved sign-in' }
foreach ($key in $sample.Keys) {
    if ((Get-ItemPropertyValue -LiteralPath $settings -Name $key) -cne $sample[$key]) { throw "Setting changed on reinstall: $key" }
}
Expand-Archive .\build\release\Airkeep-Portable-x64.zip -DestinationPath "$env:RUNNER_TEMP\portable"
if ((Get-FileHash "$env:RUNNER_TEMP\portable\WslPulse.exe").Hash -ne $before) { throw 'Portable binary differs' }
foreach ($resource in 'SKILL.md','agents/openai.yaml','references/examples.md') {
    $relative = "skills/airkeep-mcp/$resource"
    $expected = (Get-FileHash -LiteralPath $relative).Hash
    foreach ($folder in $root,"$env:RUNNER_TEMP\portable") {
        if ((Get-FileHash -LiteralPath (Join-Path $folder $relative)).Hash -ne $expected) {
            throw "Skill mismatch for $resource"
        }
    }
}
Write-Host 'Both installed and portable MCP skills verified.'
# Exercise the packaged service on a disposable hosted runner only.
# No production service, user profile or Windows startup entry is changed.
if ($env:GITHUB_EVENT_NAME -eq 'push') {
    $id = 'WslPulsePrivileged'
    $serviceKey = "HKLM:\SYSTEM\CurrentControlSet\Services\$id"
    $folder = Join-Path $env:ProgramFiles 'WSL Pulse Privileged'
    if ((Test-Path $serviceKey) -or (Test-Path $folder)) { throw 'Expected a clean service environment' }
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $sid = $identity.User.Value
    if (![Security.Principal.WindowsPrincipal]::new($identity).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        throw 'Service test requires the hosted runner administrator'
    }
    function Invoke-PulseServiceTest([string]$Operation, [int]$Mask) {
        $params = "--pulse-service $Operation $sid $Mask"
        $proc = Start-Process "$root\WslPulse.exe" -ArgumentList $params -WindowStyle Hidden -PassThru -Wait
        if ($proc.ExitCode) { throw "Service $Operation failed with $($proc.ExitCode)" }
        if ($Operation -eq 'remove') { return }
        $info = Get-CimInstance Win32_Service -Filter "Name='$id'"
        $expectedState = if ($Operation -eq 'stop') { 'Stopped' } else { 'Running' }
        $command = '"' + $folder + '\WslPulseService.exe" --service ' + $sid + ' ' + $before.ToLowerInvariant() + ' ' + $Mask
        if ($info.DisplayName -cne 'Airkeep Service' -or $info.State -ne $expectedState -or $info.StartMode -ne 'Auto' -or $info.PathName -cne $command) {
            throw "Unexpected service state after $Operation"
        }
        if ((Get-FileHash "$folder\WslPulseService.exe").Hash -ne (Get-FileHash .\build\WslPulseService.exe).Hash) {
            throw 'Service executable differs from the build'
        }
    }
    Invoke-PulseServiceTest install 1
    try {
        Invoke-PulseServiceTest stop 1
        Invoke-PulseServiceTest start 1
        Invoke-PulseServiceTest update 3
    } finally {
        Invoke-PulseServiceTest remove 3
    }
    if ((Test-Path $serviceKey) -or (Test-Path "$folder\WslPulseService.exe")) { throw 'Service removal incomplete' }
    Write-Host 'Automatic service registration, stop, start, permission update and removal verified.'
}
$p = Start-Process "$root\unins000.exe" -ArgumentList '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -WindowStyle Hidden -Wait -PassThru
if ($p.ExitCode -or (Test-Path "$root\WslPulse.exe") -or
    (Test-Path "$root\skills\airkeep-mcp\SKILL.md")) { throw 'Uninstall failed' }
Write-Host 'Installer, profile preservation on reinstall, portable package and uninstaller verified.'
