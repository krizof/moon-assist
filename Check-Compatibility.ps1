param([Parameter(Mandatory=$true)][string]$GameDirectory)
$ErrorActionPreference = 'Stop'
$gamePath = (Resolve-Path -LiteralPath $GameDirectory).Path
$assembly = Join-Path $gamePath 'GameAssembly.dll'
$exe = Join-Path $gamePath 'MoonSweepers.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'MoonSweepers.exe is missing from this directory.' }
$hash = (Get-FileHash -LiteralPath $assembly -Algorithm SHA256).Hash.ToLowerInvariant()
$supported = $hash -eq 'f76bd4f373cce1a0cbfd9776aec62c4cc3f81db83aa64f4f889023c014744e59'
$metadata = Join-Path $gamePath 'MoonSweepers_Data\il2cpp_data\Metadata\global-metadata.dat'
# Only compatibility facts are printed: no account names, save data or absolute paths.
[ordered]@{
    GameAssemblySha256 = $hash
    GameAssemblyBytes = (Get-Item -LiteralPath $assembly).Length
    MetadataPresent = (Test-Path -LiteralPath $metadata -PathType Leaf)
    VerifiedProfile = $(if ($supported) { '1.0.7 / Steam build 27085255' } else { 'NONE - requires an inspected build profile' })
    NativeHooksAllowed = $supported
} | ConvertTo-Json
