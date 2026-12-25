# Make the Nexus release archives:
#   1. Talk Framing <ver>.zip         (MO2 / Vortex ready: DLL, INI, GPL-3.0 license & notices)
#   2. Talk Framing <ver> source.zip  (complete GPL-3.0 corresponding source including CommonLibSSE-NG)
# Usage: tools\package.ps1 [-OutDir <folder>] [-Force]   (default OutDir: releases\)
param(
    [string]$OutDir,
    [switch]$Force
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (-not $OutDir) { $OutDir = Join-Path $root 'releases' }
$version = [regex]::Match((Get-Content "$root\CMakeLists.txt" -Raw), 'project\(TalkFraming VERSION ([\d.]+)').Groups[1].Value
$modZip = Join-Path $OutDir "Talk Framing $version.zip"
$sourceZip = Join-Path $OutDir "Talk Framing $version source.zip"

foreach ($zip in $modZip, $sourceZip) {
    if (Test-Path $zip) {
        if ($Force) { Remove-Item $zip -Force }
        else { Write-Output "$zip already exists: pass -Force to overwrite"; exit 1 }
    }
}

$dll = "$root\build\Release\TalkFraming.dll"
if (-not (Test-Path $dll)) { Write-Output "Missing $dll — run build.cmd Release first"; exit 1 }

# Privacy / path-leak scan on the compiled DLL before packaging.
$dllText = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes($dll))
foreach ($pattern in 'C:\\Users\\', 'G:\\', '\\mods\\') {
    if ($dllText -match $pattern) {
        Write-Output "PATH LEAK DETECTED in TalkFraming.dll matching: $pattern"
        exit 1
    }
}

Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem

function New-Archive($zip, $files) {
    $archive = [IO.Compression.ZipFile]::Open($zip, 'Create')
    try {
        foreach ($name in $files.Keys) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $files[$name], $name)
        }
    } finally { $archive.Dispose() }
    Write-Output "PACKAGED $zip ($($files.Count) files)"
}

New-Item -ItemType Directory -Force $OutDir | Out-Null

$mod = [ordered]@{}
foreach ($f in 'LICENSE.txt', 'EXCEPTIONS.md', 'THIRD-PARTY-NOTICES.txt', 'README.txt') {
    $mod["SKSE/Plugins/TalkFraming/$f"] = "$root\$f"
}
$mod['SKSE/Plugins/TalkFraming.dll'] = $dll
$mod['SKSE/Plugins/TalkFraming.ini'] = "$root\data\TalkFraming.ini"
New-Archive $modZip $mod

if (Test-Path "$root\.git") {
    $source = [ordered]@{}
    foreach ($f in (git -C $root -c core.quotepath=off ls-files --recurse-submodules)) {
        if (Test-Path -LiteralPath "$root\$f" -PathType Leaf) {
            $source["TalkFraming/$f"] = "$root\$f"
        }
    }
    New-Archive $sourceZip $source
}
