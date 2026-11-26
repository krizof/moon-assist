param([string]$Zig = 'zig')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    & $Zig cc -target x86_64-windows-gnu -O2 -g0 -s -shared -o version.dll src/moon_assist.c src/version.def src/minhook/buffer.c src/minhook/hook.c src/minhook/trampoline.c src/minhook/hde/hde64.c -Isrc/include -lbcrypt -luser32
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    & $Zig cc -target x86_64-windows-gnu -O2 -g0 -s -municode -o MoonAssist.Diagnostics.exe src/hang_dump.c -ldbghelp
    if ($LASTEXITCODE -ne 0) { throw 'Diagnostic helper compilation failed.' }
    Write-Output (Get-FileHash -LiteralPath version.dll -Algorithm SHA256)
} finally { Pop-Location }
