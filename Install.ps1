param(
    [string]$GameDirectory = 'C:\Program Files (x86)\Steam\steamapps\common\Moon Sweepers',
    [string]$SaveDirectory = (Join-Path $env:USERPROFILE 'AppData\LocalLow\DragDropGames\MoonSweepers')
)
$ErrorActionPreference = 'Stop'
$old = $null
$GameDirectory = (Resolve-Path -LiteralPath $GameDirectory).Path
$gameExe = Join-Path $GameDirectory 'MoonSweepers.exe'
if (Get-Process MoonSweepers -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $gameExe }) { throw 'Close this Moon Sweepers installation before installing.' }
$assembly = Join-Path $GameDirectory 'GameAssembly.dll'
if ((Get-FileHash -LiteralPath $assembly -Algorithm SHA256).Hash -ne '106B28AA7DEEF1054639A5F48C2C3AE9623A309E0E49631D8B5DFA29A6D5B88F') {
    throw 'Unsupported game build. This release is for Moon Sweepers 1.0.6 build 26682829 only.'
}
$dll = Join-Path $GameDirectory 'version.dll'
$marker = Join-Path $GameDirectory 'MoonAssist.installed.json'
if (Test-Path -LiteralPath $dll) {
    if (!(Test-Path -LiteralPath $marker)) { throw 'An existing version.dll belongs to another installation. No files changed.' }
    $old = Get-Content -LiteralPath $marker -Raw | ConvertFrom-Json
    if ((Get-FileHash -LiteralPath $dll).Hash -ne $old.DllSha256) { throw 'Existing version.dll changed. No files changed.' }
}
$backup = Join-Path $PSScriptRoot ('backups\' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $backup -Force | Out-Null
$saves = $SaveDirectory
foreach ($name in @('MoonSessions','Backups')) {
    $source = Join-Path $saves $name
    if (Test-Path -LiteralPath $source) { Copy-Item -LiteralPath $source -Destination $backup -Recurse }
}
foreach ($name in @('version.dll','MoonAssist.ini','MoonAssist.installed.json','MoonAssist.Diagnostics.exe')) {
    $source = Join-Path $GameDirectory $name
    if (Test-Path -LiteralPath $source) { Copy-Item -LiteralPath $source -Destination $backup }
}
$config = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'MoonAssist.ini') -Raw
if ($config -match '(?m)^SaveRoot=\s*\S+') { throw 'Refusing to install a testing save-root configuration.' }
$helper = Join-Path $GameDirectory 'MoonAssist.Diagnostics.exe'
if ((Test-Path -LiteralPath $helper) -and (!$old.HelperSha256 -or (Get-FileHash -LiteralPath $helper).Hash -ne $old.HelperSha256)) { throw 'Existing diagnostic helper is not owned by this installation. No game files changed.' }
$boot = Join-Path $GameDirectory 'MoonSweepers_Data\boot.config'
$bootBackup = Join-Path $backup 'boot.config.original'
Copy-Item -LiteralPath $boot -Destination $bootBackup
if ($old.BootConfigBackup -and (Test-Path -LiteralPath $old.BootConfigBackup) -and (Get-FileHash -LiteralPath $boot).Hash -eq $old.BootConfigSha256) { $bootBackup = $old.BootConfigBackup }
$bootText = Get-Content -LiteralPath $boot -Raw
if ($bootText -match '(?m)^force-d3d11-bitblt-model=') { $bootText = $bootText -replace '(?m)^force-d3d11-bitblt-model=[^\r\n]*','force-d3d11-bitblt-model=1' }
else { $bootText = $bootText.TrimEnd() + "`r`nforce-d3d11-bitblt-model=1`r`n" }
[IO.File]::WriteAllText($boot,$bootText,[Text.UTF8Encoding]::new($false))
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'version.dll') -Destination $dll -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'MoonAssist.ini') -Destination (Join-Path $GameDirectory 'MoonAssist.ini') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'MoonAssist.Diagnostics.exe') -Destination $helper -Force
@{Version='0.8.0'; DllSha256=(Get-FileHash -LiteralPath $dll).Hash; HelperSha256=(Get-FileHash -LiteralPath $helper).Hash; Backup=$backup; Installed=(Get-Date).ToString('o'); BootConfigBackup=$bootBackup; BootConfigSha256=(Get-FileHash -LiteralPath $boot).Hash} | ConvertTo-Json | Set-Content -LiteralPath $marker -Encoding UTF8
Write-Output "Moon Assist installed. Save backup: $backup"
