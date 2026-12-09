$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$releaseFiles = @(
    'version.dll','MoonAssist.Diagnostics.exe','MoonAssist.ini',
    'Install.ps1','Uninstall.ps1','README.md','README.ru.md','VALIDATION.md',
    'CHANGELOG.md','VERSION','COOP.md','Check-Compatibility.ps1','LICENSE','THIRD-PARTY-NOTICES.txt','src/minhook/LICENSE.txt'
)
foreach ($name in $releaseFiles) {
    if (!(Test-Path -LiteralPath (Join-Path $PSScriptRoot $name) -PathType Leaf)) { throw "Missing release file: $name" }
}
$dist = Join-Path $PSScriptRoot 'dist'
New-Item -ItemType Directory -Path $dist -Force | Out-Null
$zipPath = Join-Path $dist 'MoonAssist-0.9.0-windows-x64.zip'
if (Test-Path -LiteralPath $zipPath) { throw 'Release ZIP already exists. Move it aside before repackaging.' }
$zip = [IO.Compression.ZipFile]::Open($zipPath,[IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($name in $releaseFiles) {
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Join-Path $PSScriptRoot $name),$name,[IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally { $zip.Dispose() }
$checksums = foreach ($name in @('version.dll','MoonAssist.Diagnostics.exe')) {
    ((Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $name) -Algorithm SHA256).Hash.ToLower() + '  ' + $name)
}
$checksums += ((Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLower() + '  ' + (Split-Path $zipPath -Leaf))
[IO.File]::WriteAllLines((Join-Path $dist 'SHA256SUMS.txt'),$checksums,[Text.UTF8Encoding]::new($false))
Write-Output "Created $zipPath"
