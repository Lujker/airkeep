param([string]$Compiler, [switch]$FetchCompiler)
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\.."
$dir = Join-Path $PWD 'build\release'
$binary = Get-Item .\build\WslPulse.exe
$version = $binary.VersionInfo.ProductVersion
if (!$version -or ($env:GITHUB_REF_TYPE -eq 'tag' -and $env:GITHUB_REF_NAME -ne "v$version")) {
    throw 'Version resource and release tag must match'
}
# A pre-upgrade copy must never run a binary that would treat the copy
# switch as an ordinary monitor launch.
if ($binary.VersionInfo.ProductName -ne 'Airkeep' -or
    -not [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($binary.FullName)).Contains('--setup-private-copy')) {
    throw 'Rebuild Airkeep with the installer backup entry point before packaging'
}
$service = (Get-Item .\build\WslPulseService.exe).VersionInfo
if ($service.ProductName -ne 'Airkeep' -or $service.ProductVersion -ne $version -or
    $service.OriginalFilename -ne 'WslPulseService.exe' -or $service.FileDescription -ne 'Airkeep Service') {
    throw 'Rebuild both Airkeep binaries with the same version before packaging'
}
if ($FetchCompiler) {
    $package = "$PWD\build\inno-setup.exe"
    $uri = 'https://github.com/jrsoftware/issrc/releases/download/is-7_1_1/innosetup-7.1.1-x64.exe'
    $expected = '8a5a6711c3766a6e5fb74f280ba0e3551e719ce94538d901fdbd1f8f9920b3f0'
    Invoke-WebRequest -Uri $uri -OutFile $package -UseBasicParsing
    if ((Get-FileHash $package).Hash -ne $expected -or (Get-AuthenticodeSignature $package).Status -ne 'Valid') {
        throw 'Compiler verification failed'
    }
    $toolDir = "$PWD\build\inno"
    $arguments = '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /CURRENTUSER /PORTABLE=1 /DIR="' + $toolDir + '"'
    $install = Start-Process $package -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru
    if ($install.ExitCode) { throw 'Compiler setup failed' }
    $Compiler = "$toolDir\ISCC.exe"
}
if (!$Compiler) { throw 'Specify -Compiler path\to\ISCC.exe or -FetchCompiler' }
& $Compiler /Qp .\packaging\pulse.iss
if ($LASTEXITCODE) { throw 'Installer build failed' }
$zip = "$dir\Airkeep-Portable-x64.zip"
$setup = "$dir\Airkeep-Setup-x64.exe"
$skillZip = "$dir\Airkeep-MCP-skill.zip"
$demoZip = "$dir\Airkeep-Demo.zip"
$previousZip = "$dir\WSL-Pulse-Portable-x64.zip"
$previousSetup = "$dir\WSL-Pulse-Setup-x64.exe"
Compress-Archive -LiteralPath $binary.FullName -DestinationPath $zip -Force
# Package explicit files only. The standalone skill keeps its directory so
# clients can import it without the executable or the rest of the repository.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$skill = @('airkeep-mcp/SKILL.md','airkeep-mcp/agents/openai.yaml','airkeep-mcp/references/examples.md')
function Add-AirkeepSkillFiles([string]$Destination, [string]$Prefix) {
    $bundle = [IO.Compression.ZipFile]::Open($Destination,[IO.Compression.ZipArchiveMode]::Update)
    try {
        foreach ($entry in $skill) {
            $item = Get-Item -LiteralPath (Join-Path $PWD "skills/$entry") -Force
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Unexpected reference at $entry" }
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($bundle,$item.FullName,($Prefix + $entry))
        }
    } finally { $bundle.Dispose() }
}
Add-AirkeepSkillFiles $zip 'skills/'
if (Test-Path -LiteralPath $skillZip) { Remove-Item -LiteralPath $skillZip -Force }
Add-AirkeepSkillFiles $skillZip ''
# These pages use the bundled UI with a simulated bridge and invented data.
# Never add files to this archive by recursively walking a build directory.
if ($env:PULSE_WIDGET) { throw 'Clear PULSE_WIDGET before packaging the offline examples' }
# An elevated build account cannot and should not start the MCP endpoint.
# Re-render with the published samples. Standard-user QA verifies them live.
node tests/air-practice.js --bundle
if ($LASTEXITCODE) { throw 'Offline demo and lesson verification failed' }
Compress-Archive -LiteralPath 'build/airkeep/Airkeep-Try.html','build/airkeep/Airkeep-Practice.html' -DestinationPath $demoZip -Force
# Previous desktop updaters and the stable site use the exact legacy asset name.
Copy-Item -LiteralPath $zip -Destination $previousZip -Force
Copy-Item -LiteralPath $setup -Destination $previousSetup -Force
$hashes = foreach ($asset in $setup,$zip,$previousSetup,$previousZip,$skillZip,$demoZip) {
    (Get-FileHash $asset).Hash.ToLowerInvariant() + '  ' + (Split-Path $asset -Leaf)
}
[IO.File]::WriteAllLines("$dir\SHA256SUMS.txt",[string[]]$hashes,[Text.Encoding]::ASCII)
$hashes
