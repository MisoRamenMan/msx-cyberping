# 配布用の zip を作る: dist\CYBERPING-v<版>.zip
#   usage: .\tools\make-dist.ps1            (ビルドしてから作る)
#          .\tools\make-dist.ps1 -NoBuild   (今の build\ の中身で作る)
param([switch]$NoBuild)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
if (-not $NoBuild) { & (Join-Path $root 'build.ps1') | Out-Null }

# 版は README から取り、説明書とそろっているか確かめる
$utf8 = [Text.Encoding]::UTF8
if ([IO.File]::ReadAllText((Join-Path $root 'README.ja.md'), $utf8) -notmatch 'バージョン (\d+\.\d+\.\d+)') { throw '版が見つかりません' }
$ver = $Matches[1]
$guide = [IO.File]::ReadAllText((Join-Path $root 'docs\user-guide.txt'), $utf8)
if (-not $guide.StartsWith("CYBERPING $ver")) { throw 'docs\user-guide.txt の版が README.ja.md と違います' }
if (-not [IO.File]::ReadAllText((Join-Path $root 'README.md'), $utf8).Contains("Version $ver")) { throw 'README.md の版が README.ja.md と違います' }

$name = "CYBERPING-v$ver"
$dist = Join-Path $root 'dist'
New-Item -ItemType Directory -Force $dist | Out-Null
$zip = Join-Path $dist "$name.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$fs = [IO.File]::Open($zip, [IO.FileMode]::CreateNew)
$za = New-Object IO.Compression.ZipArchive($fs, [IO.Compression.ZipArchiveMode]::Create, $false, $utf8)
function Add-Bytes([string]$Entry, [byte[]]$Data) {
    $s = $za.CreateEntry("$name/$Entry", [IO.Compression.CompressionLevel]::Optimal).Open()
    try { $s.Write($Data, 0, $Data.Length) } finally { $s.Dispose() }
}
# 文章はメモ帳で読めるよう CRLF + UTF-8 (BOM 付き) にする
function Add-Text([string]$Entry, [string]$Path) {
    $t = [IO.File]::ReadAllText((Join-Path $root $Path), $utf8).Replace("`r`n", "`n").Replace("`n", "`r`n")
    Add-Bytes $Entry ([byte[]]($utf8.GetPreamble() + $utf8.GetBytes($t)))
}
try {
    foreach ($f in 'build\cyberping.dsk', 'build\CPING.BIN', 'build\CPING.DAT', 'disk\CPING.BAS') {
        Add-Bytes ([IO.Path]::GetFileName($f)) ([IO.File]::ReadAllBytes((Join-Path $root $f)))
    }
    Add-Text 'はじめにお読みください.txt' 'docs\user-guide.txt'
    Add-Text 'LICENSE.txt' 'LICENSE'
    Add-Text 'THIRD-PARTY-NOTICES.txt' 'THIRD-PARTY-NOTICES.md'
}
finally { $za.Dispose(); $fs.Dispose() }
Write-Host "created $zip ($((Get-Item $zip).Length) bytes)"
