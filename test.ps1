param([string]$Zig = 'zig')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path 'build/tests' -Force | Out-Null
    foreach ($test in @('travel-test','spatial-test','logistics-test','full-clean-test','coop-test')) {
        & $Zig cc -target x86_64-windows-gnu -O2 -g0 -o "build/tests/$test.exe" "tests/$test.c"
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $test" }
        if ($test -eq 'logistics-test') {
            $scratch = Join-Path (Resolve-Path 'build/tests').Path ([guid]::NewGuid().ToString() + '.ini')
            & "./build/tests/$test.exe" $scratch
        } else { & "./build/tests/$test.exe" }
        if ($LASTEXITCODE -ne 0) { throw "Test failed: $test" }
    }
} finally { Pop-Location }
