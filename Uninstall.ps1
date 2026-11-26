param([string]$GameDirectory = 'C:\Program Files (x86)\Steam\steamapps\common\Moon Sweepers')
$ErrorActionPreference = 'Stop'
$GameDirectory = (Resolve-Path -LiteralPath $GameDirectory).Path
$gameExe = Join-Path $GameDirectory 'MoonSweepers.exe'
if (Get-Process MoonSweepers -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $gameExe }) { throw 'Close this Moon Sweepers installation first.' }
$marker = Join-Path $GameDirectory 'MoonAssist.installed.json'
if (!(Test-Path -LiteralPath $marker)) { throw 'Moon Assist installation record not found. No files changed.' }
$record = Get-Content -LiteralPath $marker -Raw | ConvertFrom-Json
$dll = Join-Path $GameDirectory 'version.dll'
if ((Test-Path -LiteralPath $dll) -and (Get-FileHash -LiteralPath $dll).Hash -ne $record.DllSha256) { throw 'version.dll has changed. No files changed.' }
$helper = Join-Path $GameDirectory 'MoonAssist.Diagnostics.exe'
if ((Test-Path -LiteralPath $helper) -and (!$record.HelperSha256 -or (Get-FileHash -LiteralPath $helper).Hash -ne $record.HelperSha256)) { throw 'Diagnostic helper has changed. No files changed.' }
$destination = Join-Path $PSScriptRoot ('disabled\' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $destination -Force | Out-Null
$boot = Join-Path $GameDirectory 'MoonSweepers_Data\boot.config'
if ($record.BootConfigBackup -and (Test-Path -LiteralPath $record.BootConfigBackup)) {
    if ((Get-FileHash -LiteralPath $boot).Hash -eq $record.BootConfigSha256) {
        Copy-Item -LiteralPath $boot -Destination (Join-Path $destination 'boot.config.modified')
        Copy-Item -LiteralPath $record.BootConfigBackup -Destination $boot -Force
    } else { Write-Warning 'boot.config has changed since installation; keeping the current file.' }
}
foreach ($name in @('version.dll','MoonAssist.ini','MoonAssist.log','MoonAssist.installed.json','MoonAssist.Diagnostics.exe')) {
    $source = Join-Path $GameDirectory $name
    if (Test-Path -LiteralPath $source) { Move-Item -LiteralPath $source -Destination $destination }
}
Write-Output "Moon Assist disabled; files preserved at $destination. Saves are unchanged."
