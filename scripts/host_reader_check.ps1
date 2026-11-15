param([string]$VisualStudio = 'C:\Program Files\Microsoft Visual Studio\2022\Community')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$probe = Join-Path $root 'build\reader-host'
New-Item -ItemType Directory -Path $probe -Force | Out-Null
$batch = @"
@echo off
call "$VisualStudio\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 "$root\native\reader_hosttest.cpp" /Fe:reader-hosttest.exe
"@
$batchPath = Join-Path $probe 'compile.cmd'
Set-Content -LiteralPath $batchPath -Value $batch -Encoding ascii
Push-Location $probe
try {
    & cmd.exe /c $batchPath
    if ($LASTEXITCODE -ne 0) { throw 'Reader host build failed' }
    & .\reader-hosttest.exe
    if ($LASTEXITCODE -ne 0) { throw 'Reader regression failed' }
} finally { Pop-Location }
