# ビルド: build\CPING.BIN, build\CPING.DAT と build\cyberping.dsk (720KB)
#  -Test : Z80 エミュレータでの確認 (場面ごとに同時に走らせる)。-Real : PC の回線で本当に通信する確認も行う (1 分ほど)
param([switch]$Test, [switch]$Real)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
[Environment]::CurrentDirectory = $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /codepage:65001 /out:build\MakeAssets.exe tools\MakeAssets.cs tools\mock\Font.cs
if ($LASTEXITCODE -ne 0) { throw 'MakeAssets build failed' }
& .\build\MakeAssets.exe build\CPING.DAT build\assets.inc
if ($LASTEXITCODE -ne 0) { throw 'MakeAssets failed' }
& .\tools\sjasmplus\sjasmplus.exe --nologo --msg=war --lst=build/cping.lst --sym=build/cping.sym src/cping.asm
if ($LASTEXITCODE -ne 0) { throw 'assemble failed' }
# MSX の BASIC は CR+LF で行を区切る
foreach ($b in Get-ChildItem disk\*.BAS) { if ([IO.File]::ReadAllText($b.FullName) -match "(?<!\r)\n") { throw "$($b.Name) の改行が CR+LF ではない" } }
& .\tools\make-dsk.ps1 -Out build\cyberping.dsk -Files disk\AUTOEXEC.BAS, disk\CPING.BAS, build\CPING.BIN, build\CPING.DAT
Get-Item build\CPING.BIN, build\CPING.DAT, build\cyberping.dsk | Select-Object Name, Length | Format-Table -AutoSize
if ($Test -or $Real) {
    & $csc /nologo /codepage:65001 /optimize+ /out:build\Emu.exe /r:System.Drawing.dll tests\Z80.cs tests\Emu.cs
    if ($LASTEXITCODE -ne 0) { throw 'Emu.exe build failed' }
    $ps = foreach ($s in 'ok', 'loss', 'nowifi', 'noapi', 'nodns', 'noext', 'noserver', 'hang', 'nofile', 'watch') {
        $p = Start-Process build\Emu.exe $s -NoNewWindow -PassThru -RedirectStandardOutput "build\log-$s.txt" -RedirectStandardError "build\err-$s.txt"
        [void]$p.Handle
        [pscustomobject]@{ S = $s; P = $p }
    }
    $bad = 0
    foreach ($x in $ps) {
        if (-not $x.P.WaitForExit(120000)) { $x.P.Kill() }
        if ($x.P.ExitCode -eq 0) { Write-Host "ok   $($x.S)" } else { $bad++; Write-Host "FAIL $($x.S)" -ForegroundColor Red; Get-Content "build\log-$($x.S).txt", "build\err-$($x.S).txt" }
    }
    if ($bad) { exit 1 }
    Write-Host 'emulator test passed (画面: build\shot-*.png)' -ForegroundColor Green
}
if ($Real) {
    # この PowerShell の中で動かす (新しい exe だと、ルーターの UDP の返事を Windows が通さないことがある)
    $r = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes('build\Emu.exe')).EntryPoint.Invoke($null, (, [string[]]@('real')))
    if ($r -ne 0) { exit 1 }
}
