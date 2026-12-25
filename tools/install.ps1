# Build Talk Framing and install it into a local Skyrim Data / MO2 mod folder.
# Set the target folder in tools\install.local.txt (gitignored) or pass -ModDir <path>.
# The DLL only changes with the game closed; an edited ini in the mod folder is kept (new defaults go to .ini.new).
param([string]$ModDir)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (-not $ModDir) {
    $localFile = Join-Path $PSScriptRoot 'install.local.txt'
    if (Test-Path $localFile) {
        $ModDir = (Get-Content $localFile -Raw).Trim()
    }
}
if (-not $ModDir) {
    Write-Output 'Specify -ModDir <path> or create tools\install.local.txt containing your MO2 mod folder path.'
    exit 1
}

$plugins = Join-Path $ModDir 'SKSE\Plugins'
New-Item -ItemType Directory -Force $plugins | Out-Null

function Copy-Checked($src, $dstDir) {
    $name = Split-Path $src -Leaf
    Copy-Item $src $dstDir -Force
    if ((Get-FileHash $src).Hash -ne (Get-FileHash (Join-Path $dstDir $name)).Hash) { Write-Output "HASH MISMATCH: $name"; exit 1 }
    Write-Output "copied $name (hash ok)"
}

& cmd /c "`"$root\build.cmd`" Release" | Select-String -Pattern ' error |FAILED' | ForEach-Object { $_.Line }
if ($LASTEXITCODE -ne 0) { Write-Output 'BUILD FAILED'; exit 1 }
$out = Join-Path $root 'build\Release'

$iniSrc = Join-Path $root 'data\TalkFraming.ini'
$iniDst = Join-Path $plugins 'TalkFraming.ini'
$stamp = Join-Path $root 'build\installed_ini.hash'
if ((Test-Path $iniDst) -and (Test-Path $stamp) -and ((Get-FileHash $iniDst).Hash -ne (Get-Content $stamp))) {
    Copy-Item $iniSrc "$iniDst.new" -Force
    Write-Output 'ini was edited in the mod folder: kept it, new defaults written to TalkFraming.ini.new'
} else {
    Copy-Checked $iniSrc $plugins
    (Get-FileHash $iniDst).Hash | Set-Content $stamp
}

if ((Test-Path (Join-Path $plugins 'TalkFraming.dll')) -and (Get-Process SkyrimSE -ErrorAction SilentlyContinue)) {
    Write-Output 'Skyrim is running: DLL not copied (restart needed).'
    exit 0
}
Copy-Checked (Join-Path $out 'TalkFraming.dll') $plugins
Copy-Checked (Join-Path $out 'TalkFraming.pdb') $plugins
Write-Output "DEPLOYED to $ModDir"
