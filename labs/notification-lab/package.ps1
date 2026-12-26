# Package the lab for static validation only. No certificate or install step.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$out=Join-Path $root 'build\notification-lab'
$manifest=Join-Path $PSScriptRoot 'AppxManifest.xml'
$binary=Join-Path $out 'NoticeLab.exe'
# A lab build must be an x64 Windows Store AppContainer image.
$pe=[IO.File]::ReadAllBytes($binary)
$offset=[BitConverter]::ToUInt32($pe,60)
if ([BitConverter]::ToUInt32($pe,$offset) -ne 0x4550 -or
    [BitConverter]::ToUInt16($pe,$offset+4) -ne 0x8664 -or
    [BitConverter]::ToUInt16($pe,$offset+24) -ne 0x20b -or
    !([BitConverter]::ToUInt16($pe,$offset+24+70) -band 0x1000)) { throw 'Expected x64 AppContainer image' }
$files=[ordered]@{'AppxManifest.xml'=$manifest;'NoticeLab.exe'=$binary}
$ico=[IO.File]::ReadAllBytes((Join-Path $root 'build\pulse.ico'))
$map=[ordered]@{'Small.png'=48;'Medium.png'=256;'Store.png'=64}
foreach ($k in $map.Keys) {
    for ($frame=0;$frame -lt [BitConverter]::ToUInt16($ico,4);$frame++) {
        $start=6+16*$frame
        if ($ico[$start] -ne ($map[$k]%256)) { continue }
        $len=[BitConverter]::ToInt32($ico,$start+8)
        $pos=[BitConverter]::ToInt32($ico,$start+12)
        if ($len -le 0 -or $pos -lt 6 -or $pos+$len -gt $ico.Length) { throw 'Icon data is invalid' }
        $file=Join-Path $out $k
        [IO.File]::WriteAllBytes($file,[byte[]]$ico[$pos..($pos+$len-1)])
        $files[$k]=$file
        break
    }
    if (!$files.Contains($k)) { throw "No frame for $k" }
}
[xml]$xml=Get-Content -LiteralPath $manifest -Encoding UTF8 -Raw
$caps=$xml.SelectNodes("//*[local-name()='Capabilities']/*")
if ($caps.Count -ne 1 -or $caps[0].GetAttribute('Name') -ne 'userNotificationListener' -or $xml.SelectNodes("//*[local-name()='Extensions']").Count) { throw 'Unexpected manifest permissions' }
$mapping=Join-Path $out 'files.txt'
$entries=@('[Files]')+@($files.Keys|ForEach-Object { '"'+$files[$_]+'" "'+$_+'"' })
[IO.File]::WriteAllLines($mapping,$entries,[Text.Encoding]::UTF8)
$exe=(Get-Command MakeAppx.exe -CommandType Application).Source
$package=Join-Path $out 'Pulse-Notice-Lab.unsigned.msix'
& $exe pack /o /h SHA256 /f $mapping /p $package
if ($LASTEXITCODE) { throw 'SDK package validation failed' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip=[IO.Compression.ZipFile]::OpenRead($package)
try {
    $required=@($files.Keys)+@('[Content_Types].xml','AppxBlockMap.xml')
    if (Compare-Object $required @($zip.Entries.FullName)) { throw 'Unexpected archive member' }
    $h=[Security.Cryptography.SHA256]::Create()
    try {
        foreach ($k in $files.Keys) {
            $stream=$zip.GetEntry($k).Open()
            try { $digest=[BitConverter]::ToString($h.ComputeHash($stream)).Replace('-','') }
            finally { $stream.Dispose() }
            if ($digest -ne (Get-FileHash -LiteralPath $files[$k]).Hash) { throw "Mismatch for $k" }
        }
    } finally { $h.Dispose() }
} finally { $zip.Dispose() }
Write-Output 'Verified five payloads and two package metadata entries. Unsigned, never installed.'
